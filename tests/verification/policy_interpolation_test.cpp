//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

/* Unit test of engines/verification/cegar/policy_refinement/interpolation_refinement_aux.h. Only needs z3. Exit code 0 iff all checks pass. */

#include <iostream>
#include <string>
#include "engines/verification/cegar/policy_refinement/interpolation_refinement_aux.h"

using namespace POLICY_INTERPOLATION;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { ++failures; std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << ": " #cond "\n"; } } while (0)

namespace {

    Checker unlimited(z3::context& ctx) { return Checker { ctx, []() { return 60000u; } }; }

    /* Certified interpolant of (A, B) over sk; returns the result and checks its validity independently. */
    SynthResult run(z3::context& ctx, const z3::expr& A, const z3::expr& B, const std::vector<z3::expr>& sk, long long& c_strong, long long& c_weak) {
        const auto check = unlimited(ctx);
        z3::solver sa(ctx), sb(ctx);
        sa.add(A);
        sb.add(B);
        Samples smp;
        z3::model md(ctx);
        CHECK(check(sa, nullptr, &md) == z3::sat);
        smp.add(true, project(md, sk));
        CHECK(check(sb, nullptr, &md) == z3::sat);
        smp.add(false, project(md, sk));
        auto res = synthesize(check, sa, sb, sk, smp);
        if (res.status != "certified") { return res; }
        const auto e = term(ctx, sk, res.w);
        CHECK(extremum(check, sa, e, true, value(res.w, smp.a.front()), c_strong) == z3::sat);
        long long min_b = 0;
        CHECK(extremum(check, sb, e, false, value(res.w, smp.b.front()), min_b) == z3::sat);
        c_weak = min_b - 1;
        CHECK(c_strong <= c_weak);
        for (long long c: { c_strong, c_weak }) { // both ends are valid interpolants
            z3::solver s(ctx);
            s.add(A && !(e <= ctx.int_val(static_cast<int64_t>(c))));
            CHECK(s.check() == z3::unsat);
            z3::solver t(ctx);
            t.add(B && (e <= ctx.int_val(static_cast<int64_t>(c))));
            CHECK(t.check() == z3::unsat);
        }
        { // range is exact: c_strong - 1 and c_weak + 1 are not valid
            z3::solver s(ctx);
            s.add(A && !(e <= ctx.int_val(static_cast<int64_t>(c_strong - 1))));
            CHECK(s.check() == z3::sat);
            z3::solver t(ctx);
            t.add(B && (e <= ctx.int_val(static_cast<int64_t>(c_weak + 1))));
            CHECK(t.check() == z3::sat);
        }
        return res;
    }

}

int main() {
    z3::context ctx;
    const auto x = ctx.int_const("x"), y = ctx.int_const("y"), z = ctx.int_const("z");
    const auto dom = [&](const z3::expr& v) { return v >= 0 && v <= 100; };

    /* single point vs half-space: L1 bound on x, full range [5, 9] */
    {
        long long cs = 0, cw = 0;
        const auto r = run(ctx, x == 5 && y == 3 && dom(x) && dom(y), x >= 10 && dom(x) && dom(y), { x, y }, cs, cw);
        CHECK(r.status == "certified");
        CHECK(r.lang == "L1");
        CHECK((r.w == Point { 1, 0 }));
        CHECK(cs == 5);
        CHECK(cw == 9);
    }

    /* needs two variables: A = {x + y <= 4}, B = {x + y >= 9}; no single-variable separator over the domain */
    {
        long long cs = 0, cw = 0;
        const auto r = run(ctx, x + y <= 4 && dom(x) && dom(y) && dom(z), x + y >= 9 && dom(x) && dom(y) && dom(z), { x, y, z }, cs, cw);
        CHECK(r.status == "certified");
        CHECK(r.lang == "L2");
        CHECK((r.w == Point { 1, 1, 0 }));
        CHECK(cs == 4);
        CHECK(cw == 8);
    }

    /* coefficient 2 (L3): A = {2x - y <= 0}, B = {2x - y >= 3}, both with x in [0, 50] */
    {
        long long cs = 0, cw = 0;
        const auto r = run(ctx, 2 * x - y <= 0 && dom(x) && dom(y) && x <= 50, 2 * x - y >= 3 && dom(x) && dom(y) && x <= 50, { x, y }, cs, cw);
        CHECK(r.status == "certified");
        CHECK(r.lang == "L3");
        CHECK((r.w == Point { 2, -1 } || r.w == Point { -2, 1 }));
    }

    /* negative threshold side and minimization direction: A = {x >= 60}, B = {x <= 20}: -x <= c, c in [-60, -21] */
    {
        long long cs = 0, cw = 0;
        const auto r = run(ctx, x >= 60 && dom(x), x <= 20 && dom(x), { x }, cs, cw);
        CHECK(r.status == "certified");
        CHECK((r.w == Point { -1 }));
        CHECK(cs == -60);
        CHECK(cw == -21);
    }

    /* not separable by one half-space (B on both sides of A): no separator in any language */
    {
        long long cs = 0, cw = 0;
        const auto r = run(ctx, x == 50 && dom(x), (x <= 10 || x >= 90) && dom(x), { x }, cs, cw);
        CHECK(r.status == "no-separator-in-languages");
    }

    /* deadline: zero budget gives timeout, never a certificate */
    {
        z3::solver sa(ctx), sb(ctx);
        sa.add(x == 5);
        sb.add(x >= 10);
        Samples smp;
        smp.add(true, { 5 });
        smp.add(false, { 10 });
        const Checker none { ctx, []() { return 0u; } };
        CHECK(synthesize(none, sa, sb, { x }, smp).status == "timeout");
        long long out = 0;
        CHECK(extremum(none, sa, x, true, 5, out) == z3::unknown);
    }

    /* duplicate samples are ignored */
    {
        Samples smp;
        CHECK(smp.add(true, { 1, 2 }));
        CHECK(not smp.add(true, { 1, 2 }));
        CHECK(smp.add(false, { 1, 2 }));
    }

    std::cout << (failures ? "FAILED " : "OK ") << failures << " failure(s)\n";
    return failures ? 1 : 0;
}
