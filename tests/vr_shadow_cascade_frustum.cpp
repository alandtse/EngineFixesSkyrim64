#undef NDEBUG

#include "../src/fixes/detail/vr_shadow_cascade_frustum.h"

#include <cassert>
#include <cstdio>

namespace
{
    struct Frustum
    {
        float fLeft, fRight, fTop, fBottom, fNear, fFar;
        bool  bOrtho;
    };

    using Fixes::VRShadowCascadeFrustum::detail::Symmetrize;

    void CheckSymmetrized(const Frustum& a_original, float a_horizontal, float a_vertical)
    {
        const auto widened = Symmetrize(a_original);
        assert(widened.fRight == a_horizontal);
        assert(widened.fLeft == -a_horizontal);
        assert(widened.fTop == a_vertical);
        assert(widened.fBottom == -a_vertical);
        assert(widened.fNear == a_original.fNear);
        assert(widened.fFar == a_original.fFar);
        assert(!widened.bOrtho);

        const auto again = Symmetrize(widened);
        assert(again.fRight == widened.fRight && again.fTop == widened.fTop);
    }
}

int main()
{
    CheckSymmetrized({ -1.0f, 0.8f, 0.7f, -1.1f, 1.0f, 100.0f, false }, 1.0f, 1.1f);
    CheckSymmetrized({ -0.8f, 1.0f, 1.2f, -0.9f, 1.0f, 100.0f, false }, 1.0f, 1.2f);
    CheckSymmetrized({ -1.0f, 1.0f, 0.75f, -0.75f, 0.1f, 50.0f, false }, 1.0f, 0.75f);

    const Frustum ortho{ -2.0f, 1.0f, 0.5f, -3.0f, 1.0f, 10.0f, true };
    const auto    unchanged = Symmetrize(ortho);
    assert(unchanged.fLeft == ortho.fLeft && unchanged.fRight == ortho.fRight);
    assert(unchanged.fTop == ortho.fTop && unchanged.fBottom == ortho.fBottom && unchanged.bOrtho);

    std::puts("PASS: VR shadow cascade frustum symmetrize");
    return 0;
}
