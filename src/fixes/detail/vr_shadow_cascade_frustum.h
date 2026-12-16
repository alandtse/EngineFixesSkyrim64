#pragma once

#include <algorithm>

namespace Fixes::VRShadowCascadeFrustum::detail
{
    template <class Frustum>
    [[nodiscard]] Frustum Symmetrize(Frustum a_frustum)
    {
        if (a_frustum.bOrtho)
            return a_frustum;

        a_frustum.fRight = (std::max)(a_frustum.fRight, -a_frustum.fLeft);
        a_frustum.fLeft = -a_frustum.fRight;
        a_frustum.fTop = (std::max)(a_frustum.fTop, -a_frustum.fBottom);
        a_frustum.fBottom = -a_frustum.fTop;
        return a_frustum;
    }
}
