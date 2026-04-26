#include "poisson_solve.hpp"

#include <Eigen/Sparse>
#include <Eigen/SparseCholesky>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "image.hpp"
#include "polygon_raster.hpp"
#include "sampler.hpp"

namespace poissonedit {
namespace {

struct RectFactorCache {
  int rw = 0;
  int rh = 0;
  Eigen::SparseMatrix<double> A;
  Eigen::SimplicialLLT<Eigen::SparseMatrix<double>> llt;
} g_rect_cache;

void add_symmetric(std::vector<Eigen::Triplet<double>>* t, int a, int b,
                   double w) {
  t->push_back({a, b, w});
  t->push_back({b, a, w});
}

void build_grid_laplacian(int rw, int rh, Eigen::SparseMatrix<double>* a_out) {
  const int ni = rw - 2;
  const int nj = rh - 2;
  const int n = ni * nj;
  std::vector<Eigen::Triplet<double>> triplets;
  triplets.reserve(static_cast<std::size_t>(n) * 6U);
  for (int j = 0; j < nj; ++j) {
    for (int i = 0; i < ni; ++i) {
      const int idx = j * ni + i;
      triplets.push_back({idx, idx, 4.0});
      if (i + 1 < ni) {
        add_symmetric(&triplets, idx, idx + 1, -1.0);
      }
      if (j + 1 < nj) {
        add_symmetric(&triplets, idx, idx + ni, -1.0);
      }
    }
  }
  a_out->resize(n, n);
  a_out->setFromTriplets(triplets.begin(), triplets.end());
  a_out->makeCompressed();
}

void ensure_rect_factorized(int rw, int rh) {
  if (g_rect_cache.rw == rw && g_rect_cache.rh == rh &&
      g_rect_cache.A.rows() > 0) {
    return;
  }
  g_rect_cache.rw = rw;
  g_rect_cache.rh = rh;
  build_grid_laplacian(rw, rh, &g_rect_cache.A);
  g_rect_cache.llt.compute(g_rect_cache.A);
}

double mix_edge(double fs_p, double fs_q, double g_p, double g_q) {
  const double df = fs_p - fs_q;
  const double dg = g_p - g_q;
  return (std::abs(df) >= std::abs(dg)) ? df : dg;
}

bool poisson_polygon_masked(const framework2d::Image& source,
                            const framework2d::Image& dest,
                            const std::vector<std::pair<int, int>>& poly,
                            int src_anchor_x, int src_anchor_y,
                            PoissonOptions::GradientMode gradient,
                            framework2d::Image& out, std::string* out_error,
                            double* out_solve_ms) {
  if (out_error) {
    out_error->clear();
  }
  if (out_solve_ms) {
    *out_solve_ms = 0.0;
  }
  const int w = dest.width();
  const int h = dest.height();
  if (poly.size() < 3U) {
    if (out_error) {
      *out_error = "Polygon needs at least 3 vertices.";
    }
    return false;
  }
  std::vector<std::uint8_t> mask;
  rasterize_polygon_fill(poly, w, h, &mask);
  int min_px = w;
  int min_py = h;
  int max_px = 0;
  int max_py = 0;
  for (const auto& p : poly) {
    min_px = std::min(min_px, p.first);
    min_py = std::min(min_py, p.second);
    max_px = std::max(max_px, p.first);
    max_py = std::max(max_py, p.second);
  }
  const int bbox_w = max_px - min_px + 1;
  const int bbox_h = max_py - min_py + 1;
  if (src_anchor_x < 0 || src_anchor_y < 0 ||
      src_anchor_x + bbox_w > source.width() ||
      src_anchor_y + bbox_h > source.height()) {
    if (out_error) {
      *out_error =
          "Polygon bounding box must lie fully inside the source image "
          "(edit vertices on the source).";
    }
    return false;
  }

  auto in_mask = [&](int x, int y) -> bool {
    if (x < 0 || y < 0 || x >= w || y >= h) {
      return false;
    }
    return mask[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                static_cast<std::size_t>(x)] != 0;
  };

  auto is_domain_boundary = [&](int x, int y) -> bool {
    if (!in_mask(x, y)) {
      return false;
    }
    const int dx[4] = {-1, 1, 0, 0};
    const int dy[4] = {0, 0, -1, 1};
    for (int k = 0; k < 4; ++k) {
      const int nx = x + dx[k];
      const int ny = y + dy[k];
      if (!in_mask(nx, ny)) {
        return true;
      }
    }
    return false;
  };

  const int ox = src_anchor_x - min_px;
  const int oy = src_anchor_y - min_py;

  auto f_star_ch = [&](int ch, int xg, int yg) -> double {
    const float ax = static_cast<float>(ox + xg) + 0.5F;
    const float ay = static_cast<float>(oy + yg) + 0.5F;
    float rgba[4] = {};
    sample_bilinear(source, ax, ay, rgba);
    return static_cast<double>(rgba[ch]);
  };

  auto g_ch = [&](int ch, int xg, int yg) -> double {
    return static_cast<double>(
        dest.pixel(xg, yg)[static_cast<std::size_t>(ch)]);
  };

  std::vector<int> cell_id(
      static_cast<std::size_t>(w) * static_cast<std::size_t>(h), -1);
  int n_unknown = 0;
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      if (!in_mask(x, y) || is_domain_boundary(x, y)) {
        continue;
      }
      cell_id[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
              static_cast<std::size_t>(x)] = n_unknown++;
    }
  }
  if (n_unknown <= 0) {
    if (out_error) {
      *out_error = "Polygon has no interior pixels (need area > boundary).";
    }
    return false;
  }

  std::vector<Eigen::Triplet<double>> triplets;
  triplets.reserve(static_cast<std::size_t>(n_unknown) * 6U);
  const int dx[4] = {-1, 1, 0, 0};
  const int dy[4] = {0, 0, -1, 1};
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const int id =
          cell_id[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                  static_cast<std::size_t>(x)];
      if (id < 0) {
        continue;
      }
      int deg = 0;
      for (int k = 0; k < 4; ++k) {
        const int nx = x + dx[k];
        const int ny = y + dy[k];
        if (!in_mask(nx, ny)) {
          continue;
        }
        ++deg;
        const int nid =
            cell_id[static_cast<std::size_t>(ny) * static_cast<std::size_t>(w) +
                    static_cast<std::size_t>(nx)];
        if (nid >= 0 && id < nid) {
          add_symmetric(&triplets, id, nid, -1.0);
        }
      }
      triplets.push_back({id, id, static_cast<double>(deg)});
    }
  }

  Eigen::SparseMatrix<double> A(n_unknown, n_unknown);
  A.setFromTriplets(triplets.begin(), triplets.end());
  A.makeCompressed();
  Eigen::SimplicialLLT<Eigen::SparseMatrix<double>> llt;
  llt.compute(A);
  if (llt.info() == Eigen::NumericalIssue) {
    if (out_error) {
      *out_error = "Polygon domain: Cholesky factorization failed.";
    }
    return false;
  }

  out = dest.clone();
  const int c_count = 3;
  const auto t0 = std::chrono::steady_clock::now();

  for (int c = 0; c < c_count; ++c) {
    Eigen::VectorXd b = Eigen::VectorXd::Zero(n_unknown);
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        const int id =
            cell_id[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                    static_cast<std::size_t>(x)];
        if (id < 0) {
          continue;
        }
        double sum_mix = 0.0;
        double sum_g = 0.0;
        for (int k = 0; k < 4; ++k) {
          const int nx = x + dx[k];
          const int ny = y + dy[k];
          if (!in_mask(nx, ny)) {
            continue;
          }
          const double fs_p = f_star_ch(c, x, y);
          const double fs_q = f_star_ch(c, nx, ny);
          const double g_p = g_ch(c, x, y);
          const double g_q = g_ch(c, nx, ny);
          if (gradient == PoissonOptions::GradientMode::kMixing) {
            sum_mix += mix_edge(fs_p, fs_q, g_p, g_q);
          } else {
            sum_mix += (fs_p - fs_q);
          }
          if (is_domain_boundary(nx, ny)) {
            sum_g += g_ch(c, nx, ny);
          }
        }
        b(id) = sum_mix + sum_g;
      }
    }

    const Eigen::VectorXd u = llt.solve(b);
    if (llt.info() == Eigen::NumericalIssue) {
      if (out_error) {
        *out_error = "Polygon domain: sparse solve failed.";
      }
      return false;
    }
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        const int id =
            cell_id[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                    static_cast<std::size_t>(x)];
        if (id < 0) {
          continue;
        }
        const int v = static_cast<int>(std::lround(u[id]));
        const int clamped = std::max(0, std::min(255, v));
        out.pixel(x, y)[static_cast<std::size_t>(c)] =
            static_cast<std::uint8_t>(clamped);
      }
    }
  }

  const auto t1 = std::chrono::steady_clock::now();
  if (out_solve_ms) {
    *out_solve_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
  }
  return true;
}

}  // namespace

bool poisson_seamless_clone(const framework2d::Image& source,
                            const framework2d::Image& dest, int src_x,
                            int src_y, int dst_x, int dst_y, int rw, int rh,
                            const PoissonOptions& opts, framework2d::Image& out,
                            std::string* out_error, double* out_solve_ms) {
  if (opts.domain == PoissonOptions::DomainMode::kPolygon) {
    return poisson_polygon_masked(source, dest, opts.polygon_dest_px, src_x,
                                  src_y, opts.gradient, out, out_error,
                                  out_solve_ms);
  }

  if (out_error) {
    out_error->clear();
  }
  if (out_solve_ms) {
    *out_solve_ms = 0.0;
  }
  if (source.channels() != dest.channels() ||
      (source.channels() != 3 && source.channels() != 4)) {
    if (out_error) {
      *out_error = "Source and dest must be both RGB or both RGBA.";
    }
    return false;
  }
  if (rw < 3 || rh < 3) {
    if (out_error) {
      *out_error = "Rect width/height must be at least 3 (need interior).";
    }
    return false;
  }
  if (src_x < 0 || src_y < 0 || src_x + rw > source.width() ||
      src_y + rh > source.height() || dst_x < 0 || dst_y < 0 ||
      dst_x + rw > dest.width() || dst_y + rh > dest.height()) {
    if (out_error) {
      *out_error = "Rect must lie fully inside both images.";
    }
    return false;
  }

  const int ni = rw - 2;
  const int nj = rh - 2;
  const int n = ni * nj;
  if (n <= 0) {
    return false;
  }

  out = dest.clone();

  ensure_rect_factorized(rw, rh);
  if (g_rect_cache.llt.info() == Eigen::NumericalIssue) {
    if (out_error) {
      *out_error = "SIMPLICIAL Cholesky factorization failed.";
    }
    return false;
  }

  const int ox = src_x - dst_x;
  const int oy = src_y - dst_y;
  const int c_count = 3;

  auto f_star_ch = [&](int ch, int xg, int yg) -> double {
    const float ax = static_cast<float>(ox + xg) + 0.5F;
    const float ay = static_cast<float>(oy + yg) + 0.5F;
    float rgba[4] = {};
    sample_bilinear(source, ax, ay, rgba);
    return static_cast<double>(rgba[ch]);
  };

  auto g_ch = [&](int ch, int xg, int yg) -> double {
    return static_cast<double>(
        dest.pixel(xg, yg)[static_cast<std::size_t>(ch)]);
  };

  auto is_rect_border = [&](int lx, int ly) {
    return lx == 0 || lx == rw - 1 || ly == 0 || ly == rh - 1;
  };

  const auto t0 = std::chrono::steady_clock::now();

  for (int c = 0; c < c_count; ++c) {
    Eigen::VectorXd b = Eigen::VectorXd::Zero(n);
    for (int j = 0; j < nj; ++j) {
      for (int i = 0; i < ni; ++i) {
        const int idx = j * ni + i;
        const int lx = i + 1;
        const int ly = j + 1;
        const int X = dst_x + lx;
        const int Y = dst_y + ly;

        if (opts.gradient == PoissonOptions::GradientMode::kImporting) {
          const double s = 4.0 * f_star_ch(c, X, Y) - f_star_ch(c, X - 1, Y) -
                           f_star_ch(c, X + 1, Y) - f_star_ch(c, X, Y - 1) -
                           f_star_ch(c, X, Y + 1);
          b(idx) = s;
          const int dxx[4] = {-1, 1, 0, 0};
          const int dyy[4] = {0, 0, -1, 1};
          for (int t = 0; t < 4; ++t) {
            const int nx = X + dxx[t];
            const int ny = Y + dyy[t];
            const int lxx = nx - dst_x;
            const int lyy = ny - dst_y;
            if (is_rect_border(lxx, lyy)) {
              b(idx) += g_ch(c, nx, ny);
            }
          }
        } else {
          const int dxx[4] = {-1, 1, 0, 0};
          const int dyy[4] = {0, 0, -1, 1};
          double sum_mix = 0.0;
          double sum_g = 0.0;
          for (int t = 0; t < 4; ++t) {
            const int nx = X + dxx[t];
            const int ny = Y + dyy[t];
            const int lxx = nx - dst_x;
            const int lyy = ny - dst_y;
            const double fs_p = f_star_ch(c, X, Y);
            const double fs_q = f_star_ch(c, nx, ny);
            const double g_p = g_ch(c, X, Y);
            const double g_q = g_ch(c, nx, ny);
            sum_mix += mix_edge(fs_p, fs_q, g_p, g_q);
            if (is_rect_border(lxx, lyy)) {
              sum_g += g_ch(c, nx, ny);
            }
          }
          b(idx) = sum_mix + sum_g;
        }
      }
    }

    const Eigen::VectorXd u = g_rect_cache.llt.solve(b);
    if (g_rect_cache.llt.info() == Eigen::NumericalIssue) {
      if (out_error) {
        *out_error = "Sparse solve failed for channel.";
      }
      return false;
    }
    for (int j = 0; j < nj; ++j) {
      for (int i = 0; i < ni; ++i) {
        const int idx = j * ni + i;
        const int lx = i + 1;
        const int ly = j + 1;
        const int X = dst_x + lx;
        const int Y = dst_y + ly;
        const int v = static_cast<int>(std::lround(u[idx]));
        const int clamped = std::max(0, std::min(255, v));
        out.pixel(X, Y)[static_cast<std::size_t>(c)] =
            static_cast<std::uint8_t>(clamped);
      }
    }
  }

  const auto t1 = std::chrono::steady_clock::now();
  if (out_solve_ms) {
    *out_solve_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
  }
  return true;
}

}  // namespace poissonedit
