#include "camera/ccamerahintmanager.h"

#include "debug/idebugdraw.h"
#include "viewport/cviewport.h"

namespace rtc {

//------------------------------------------------------------------------------------------
void CCameraHintManager::setDefaultCamera(TCameraId const cameraId, STransition const& transition)
{
    mDefaultCamera     = cameraId;
    mDefaultTransition = transition;
}
//------------------------------------------------------------------------------------------
void CCameraHintManager::setEnabled(bool const enabled)
{
    mEnabled = enabled;
    if (!enabled)
    {
        mActiveHint = nullptr;
    }
}
//------------------------------------------------------------------------------------------
void CCameraHintManager::onHintRemoved(CCameraHint const& hint)
{
    if (&hint == mActiveHint)
    {
        mActiveHint = nullptr;
    }
}
//------------------------------------------------------------------------------------------
STransition CCameraHintManager::chooseTransition(CCameraHint const* const from, CCameraHint const* const to) const
{
    if (mTransitionOverride)
    {
        return *mTransitionOverride;
    }
    // Leaving a hint for something of lower priority (an enclosing hint or the default camera)
    // uses the hint's exit transition if it has one.
    bool const leavingDownwards = from && (!to || to->getPriority() < from->getPriority());
    if (leavingDownwards && from->getExitTransition())
    {
        return *from->getExitTransition();
    }
    return to ? to->getEnterTransition() : mDefaultTransition;
}
//------------------------------------------------------------------------------------------
bool CCameraHintManager::update(Vector3 const& subjectPosition, CViewport& viewport)
{
    if (!mEnabled)
    {
        return false;
    }

    CCameraHint const* const best   = findBestHint(subjectPosition, mActiveHint, mStickyMargin);
    TCameraId const          wanted = best ? best->getCameraId() : mDefaultCamera;

    if (best != mActiveHint)
    {
        STransition const transition = chooseTransition(mActiveHint, best);
        mActiveHint                  = best;
        if (wanted != viewport.getCameraId())
        {
            viewport.setCamera(wanted, transition);
            return true;
        }
        return false;
    }

    // Same hint as last frame, but the viewport was pointed elsewhere (e.g. hints were just
    // re-enabled after manual control): hand it back.
    if (wanted != kInvalidCameraId && wanted != viewport.getCameraId())
    {
        viewport.setCamera(wanted, mTransitionOverride.value_or(mDefaultTransition));
        return true;
    }
    return false;
}
//------------------------------------------------------------------------------------------
void CCameraHintManager::drawDebug(IDebugDraw& draw) const
{
    for (auto const& hint : getHints())
    {
        ColourValue colour(0.95f, 0.8f, 0.2f);
        if (!hint->isEnabled())
        {
            colour = ColourValue(0.4f, 0.4f, 0.4f);
        }
        else if (hint.get() == mActiveHint)
        {
            colour = ColourValue(0.2f, 1.0f, 0.35f);
        }

        switch (hint->getShape())
        {
            case CGameHint::EShape::Box: draw.box(hint->getBox(), colour); break;
            case CGameHint::EShape::Sphere:
                draw.sphere(hint->getSphere().getCenter(), hint->getSphere().getRadius(), colour, 32);
                break;
        }
    }
}

} // namespace rtc
