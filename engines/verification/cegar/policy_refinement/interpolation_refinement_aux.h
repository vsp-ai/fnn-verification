//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

/* Solver-level parts of interpolation_refinement.cpp, which only depend on z3 (unit test: tests/verification/policy_interpolation_test.cpp). */

#ifndef PLAJA_INTERPOLATION_REFINEMENT_AUX_H
#define PLAJA_INTERPOLATION_REFINEMENT_AUX_H

#include <algorithm>
#include <functional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <z3++.h>

namespace POLICY_INTERPOLATION {

    using Point = std::vector<long long>;

    struct Language { const char* name; long long K; long long R; }; // |w_v| <= K, #nonzero <= R (R < 0: all variables)
    inline const std::vector<Language>& languages() {
        static const std::vector<Language> l { { "L1", 1, 1 }, { "L2", 1, 2 }, { "L3", 2, 3 }, { "L4", 4, 4 }, { "L5", 8, -1 }, { "L6", 16, -1 } };
        return l;
    }

    /** Solver checks under a global deadline (ms_left() == 0: unknown without calling the solver). */
    struct Checker {
        z3::context& ctx;
        std::function<unsigned()> ms_left;

        z3::check_result operator()(z3::solver& s, const z3::expr* extra, z3::model* model) const {
            const auto ms = ms_left();
            if (ms == 0) { return z3::unknown; }
            z3::params prm(ctx);
            prm.set("timeout", ms);
            s.set(prm);
            if (extra) {
                s.push();
                s.add(*extra);
            }
            const auto r = s.check();
            if (r == z3::sat and model) { *model = s.get_model(); }
            if (extra) { s.pop(); }
            return r;
        }
    };

    inline z3::expr term(z3::context& ctx, const std::vector<z3::expr>& sk, const Point& w) {
        z3::expr e = ctx.int_val(0);
        bool first = true;
        for (std::size_t j = 0; j < w.size(); ++j) {
            if (w[j] == 0) { continue; }
            const z3::expr t = w[j] == 1 ? sk[j] : ctx.int_val(static_cast<int64_t>(w[j])) * sk[j];
            e = first ? t : e + t;
            first = false;
        }
        return e;
    }

    inline long long value(const Point& w, const Point& pt) {
        long long v = 0;
        for (std::size_t j = 0; j < w.size(); ++j) { v += w[j] * pt[j]; }
        return v;
    }

    inline Point project(const z3::model& md, const std::vector<z3::expr>& sk) {
        Point pt;
        for (const auto& v: sk) {
            int64_t val = 0;
            const auto e = md.eval(v, true);
            if (not e.is_numeral_i64(val)) { throw std::runtime_error("Policy interpolation: non-integer state value in model."); }
            pt.push_back(val);
        }
        return pt;
    }

    /** Sample sets (positive A, negative B) with duplicate detection. */
    struct Samples {
        std::vector<Point> a, b;
        std::set<Point> keysA, keysB;

        bool add(bool side_a, Point pt) {
            if (not (side_a ? keysA : keysB).insert(pt).second) { return false; }
            (side_a ? a : b).push_back(std::move(pt));
            return true;
        }
    };

    /** One candidate in language L: integer w != 0, c with w.u <= c (u in A), w.v >= c + 1 (v in B), minimizing
     * (#nonzero, sum |w_v|) lexicographically. */
    inline z3::check_result synth_candidate(z3::context& ctx, std::size_t n, const Samples& smp, const Language& L, unsigned timeout_ms, Point& w_out, long long& c_out) {
        z3::optimize o(ctx);
        z3::params po(ctx);
        po.set("timeout", std::max(1u, timeout_ms));
        o.set(po);
        std::vector<z3::expr> w;
        z3::expr_vector nonzero(ctx);
        z3::expr nnz = ctx.int_val(0), abs_sum = ctx.int_val(0);
        for (std::size_t j = 0; j < n; ++j) {
            w.push_back(ctx.int_const(("interpolation_w_" + std::to_string(j)).c_str()));
            o.add(w[j] <= ctx.int_val(static_cast<int64_t>(L.K)) && w[j] >= ctx.int_val(static_cast<int64_t>(-L.K)));
            nonzero.push_back(w[j] != 0);
            nnz = nnz + z3::ite(w[j] != 0, ctx.int_val(1), ctx.int_val(0));
            abs_sum = abs_sum + z3::ite(w[j] >= 0, w[j], -w[j]);
        }
        const z3::expr cc = ctx.int_const("interpolation_c");
        o.add(z3::mk_or(nonzero));
        if (L.R >= 0) { o.add(nnz <= ctx.int_val(static_cast<int64_t>(L.R))); }
        const auto lin = [&](const Point& pt) {
            z3::expr e = ctx.int_val(0);
            for (std::size_t j = 0; j < n; ++j) { if (pt[j] != 0) { e = e + ctx.int_val(static_cast<int64_t>(pt[j])) * w[j]; } }
            return e;
        };
        for (const auto& u: smp.a) { o.add(lin(u) <= cc); }
        for (const auto& v: smp.b) { o.add(lin(v) >= cc + 1); }
        o.minimize(nnz);
        o.minimize(abs_sum);
        const auto r = o.check();
        if (r != z3::sat) { return r; }
        const auto md = o.get_model();
        w_out.assign(n, 0);
        for (std::size_t j = 0; j < n; ++j) { w_out[j] = md.eval(w[j], true).get_numeral_int64(); }
        c_out = md.eval(cc, true).get_numeral_int64();
        return r;
    }

    struct SynthResult {
        std::string status = "no-separator-in-languages"; // certified | timeout | sample-repeat | no-separator-in-languages
        std::string lang = "-";
        Point w;
    };

    /** Counterexample-guided point synthesis over the language ladder; sa holds A, sb holds B (unchanged on return);
     * smp holds at least one sample per side; a SAT validation adds the model's s_k to the failing side, an UNSAT
     * language moves to the next language keeping the samples. Certified: A & not I and B & I are UNSAT. */
    inline SynthResult synthesize(const Checker& check, z3::solver& sa, z3::solver& sb, const std::vector<z3::expr>& sk, Samples& smp) {
        auto& ctx = check.ctx;
        SynthResult res;
        for (const auto& L: languages()) {
            while (true) {
                if (check.ms_left() == 0) { res.status = "timeout"; return res; }
                Point cand;
                long long c = 0;
                const auto r = synth_candidate(ctx, sk.size(), smp, L, check.ms_left(), cand, c);
                if (r == z3::unknown) { res.status = "timeout"; return res; }
                if (r == z3::unsat) { break; } // next language
                const z3::expr I = term(ctx, sk, cand) <= ctx.int_val(static_cast<int64_t>(c));
                const z3::expr not_I = !I;
                z3::model ma(ctx), mb(ctx);
                const auto ra = check(sa, &not_I, &ma);
                const auto rb = check(sb, &I, &mb);
                if (ra == z3::unsat and rb == z3::unsat) {
                    res.status = "certified";
                    res.lang = L.name;
                    res.w = cand;
                    return res;
                }
                if (ra == z3::unknown or rb == z3::unknown) { res.status = "timeout"; return res; }
                bool added = false;
                if (ra == z3::sat) { added |= smp.add(true, project(ma, sk)); }
                if (rb == z3::sat) { added |= smp.add(false, project(mb, sk)); }
                if (not added) { res.status = "sample-repeat"; return res; } // cannot happen for a sound encoding
            }
        }
        return res;
    }

    /** Exact max (maximize) or min of the integer term e over the solver's formula, starting from an attained value:
     * galloping until UNSAT, then binary search; every SAT answer moves to the model's value. */
    inline z3::check_result extremum(const Checker& check, z3::solver& s, const z3::expr& e, bool maximize, long long start, long long& out) {
        auto& ctx = check.ctx;
        long long best = start, step = 1;
        z3::model md(ctx);
        while (true) {
            const z3::expr q = maximize ? (e >= ctx.int_val(static_cast<int64_t>(best + step))) : (e <= ctx.int_val(static_cast<int64_t>(best - step)));
            const auto r = check(s, &q, &md);
            if (r == z3::unknown) { return r; }
            if (r == z3::unsat) { break; }
            best = md.eval(e, true).get_numeral_int64();
            step *= 2;
        }
        long long lo = best, hi = maximize ? best + step - 1 : best - step + 1; // best attained, beyond hi infeasible
        while (maximize ? lo < hi : lo > hi) {
            const long long mid = maximize ? lo + (hi - lo + 1) / 2 : lo - (lo - hi + 1) / 2;
            const z3::expr q = maximize ? (e >= ctx.int_val(static_cast<int64_t>(mid))) : (e <= ctx.int_val(static_cast<int64_t>(mid)));
            const auto r = check(s, &q, &md);
            if (r == z3::unknown) { return r; }
            if (r == z3::sat) { lo = md.eval(e, true).get_numeral_int64(); }
            else { hi = maximize ? mid - 1 : mid + 1; }
        }
        out = lo;
        return z3::sat;
    }

}

#endif //PLAJA_INTERPOLATION_REFINEMENT_AUX_H