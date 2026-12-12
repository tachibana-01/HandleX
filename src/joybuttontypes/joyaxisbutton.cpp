/* antimicrox Gamepad to KB+M event mapper
 * Copyright (C) 2015 Travis Nickles <nickles.travis@gmail.com>
 * Copyright (C) 2020 Jagoda Górska <juliagoda.pl@protonmail>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "joyaxisbutton.h"

#include "event.h"
#include "globalvariables.h"
#include "inputdevice.h"
#include "joyaxis.h"
#include "joybutton.h"
#include "setjoystick.h"
#include "vdpad.h"

#include <cmath>

#include <QDebug>

JoyAxisButton::JoyAxisButton(JoyAxis *axis, int index, int originset, SetJoystick *parentSet, QObject *parent)
    : JoyGradientButton(index, originset, parentSet, parent)
{
    m_axis = axis;
}

QString JoyAxisButton::getPartialName(bool forceFullFormat, bool displayNames) const
{
    QString temp = QString(m_axis->getPartialName(forceFullFormat, displayNames));
    temp.append(": ");

    if (!buttonName.isEmpty() && displayNames)
    {
        if (forceFullFormat)
        {
            temp.append(tr("Button")).append(" ");
        }

        temp.append(buttonName);
    } else if (!defaultButtonName.isEmpty() && displayNames)
    {
        if (forceFullFormat)
        {
            temp.append(tr("Button")).append(" ");
        }

        temp.append(defaultButtonName);
    } else
    {
        QString buttontype = QString();

        switch (m_index_sdl)
        {
        case 0:
            buttontype = tr("Negative");
            break;

        case 1:
            buttontype = tr("Positive");
            break;

        default:
            buttontype = tr("Unknown");
            break;
        }

        temp.append(tr("Button")).append(" ").append(buttontype);
    }

    return temp;
}

QString JoyAxisButton::getXmlName() { return GlobalVariables::JoyAxisButton::xmlName; }

void JoyAxisButton::setChangeSetCondition(SetChangeCondition condition, bool passive, bool updateActiveString)
{
    SetChangeCondition oldCondition = setSelectionCondition;

    if ((condition != setSelectionCondition) && !passive)
    {
        if ((condition == SetChangeWhileHeld) || (condition == SetChangeTwoWay))
        {
            // Set new condition
            emit setAssignmentChanged(m_index_sdl, m_axis->getIndex(), setSelection, condition);
        } else if ((setSelectionCondition == SetChangeWhileHeld) || (setSelectionCondition == SetChangeTwoWay))
        {
            // Remove old condition
            emit setAssignmentChanged(m_index_sdl, m_axis->getIndex(), setSelection, SetChangeDisabled);
        }

        setSelectionCondition = condition;
    } else if (passive)
    {
        setSelectionCondition = condition;
    }

    if (setSelectionCondition == SetChangeDisabled)
    {
        setChangeSetSelection(-1);
    }

    if (setSelectionCondition != oldCondition)
    {
        if (updateActiveString)
        {
            buildActiveZoneSummaryString();
        }

        emit propertyUpdated();
    }
}

/**
 * @brief Get the distance that an element is away from its assigned
 *     dead zone
 * @return Normalized distance away from dead zone
 */
double JoyAxisButton::getDistanceFromDeadZone() { return m_axis->getDistanceFromDeadZone(); }

/**
 * @brief Get the distance factor that should be used for mouse movement
 * @return Distance factor that should be used for mouse movement
 */
double JoyAxisButton::getMouseDistanceFromDeadZone() { return this->getDistanceFromDeadZone(); }

// HandleX 005. Only a plain vertical wheel assignment opts in. The existing
// slot queue, timer and eventReset() still own the lifetime of each press.
void JoyAxisButton::wheelEventVertical()
{
    if (!m_axis->wheelCurveEnabled() || this != m_axis->getPAxisButton() ||
        !InputDevice::simpleWheelCode(m_axis))
    {
        JoyGradientButton::wheelEventVertical();
        return;
    }

    auto *slot = currentWheelVerticalEvent ? currentWheelVerticalEvent : mouseWheelVerticalEventQueue.value(0);
    if (!slot || !getActiveSlots().contains(slot) || !m_parentSet ||
        m_parentSet->getInputDevice()->outputBlocked(this))
    {
        mouseWheelVerticalEventTimer.stop();
        mouseWheelVerticalEventQueue.clear();
        return;
    }
    if (currentWheelVerticalEvent)
    {
        mouseWheelVerticalEventQueue.clear();
        mouseWheelVerticalEventQueue.enqueue(slot);
        m_wheelMoving = false;
    }

    // getDistanceFromDeadZone already maps [dead, full] to [0, 1]. At a
    // zero-speed plateau keep sampling at a bounded rate without scrolling.
    const double rate = m_axis->getMaxZoneValue() > m_axis->getDeadZone()
                            ? wheelSpeedY * m_axis->wheelCurve().evaluate(getDistanceFromDeadZone())
                            : 0.0;
    if (!(rate > 0.0))
    {
        m_wheelMoving = false;
    }
    else
    {
        // Preserve a single immediate step for short taps. Integrate real
        // elapsed time and carry fractional detents across speed changes.
        // Bound catch-up after a stalled event loop or system wake.
        if (!m_wheelMoving)
            m_wheelFraction = 1.0;
        else
            m_wheelFraction += rate * qMin(0.1, wheelVerticalTime.nsecsElapsed() * 1e-9);
        m_wheelMoving = true;
        const int steps = static_cast<int>(m_wheelFraction);
        m_wheelFraction -= steps;
        for (int i = 0; i < qMin(steps, 3); ++i)
        {
            sendevent(slot, true);
            sendevent(slot, false);
        }
    }
    wheelVerticalTime.restart();
    if (!mouseWheelVerticalEventTimer.isActive() || mouseWheelVerticalEventTimer.interval() != 5)
        mouseWheelVerticalEventTimer.start(5);
}

void JoyAxisButton::setVDPad(VDPad *vdpad)
{
    if (m_axis->isPartControlStick())
    {
        m_axis->removeControlStick();
    }

    JoyButton::setVDPad(vdpad);
}

/**
 * @brief Set the turbo mode that the button should use
 * @param Mode that should be used
 */
void JoyAxisButton::setTurboMode(TurboMode mode)
{
    if (isPartRealAxis())
    {
        currentTurboMode = mode;
    }
}

/**
 * @brief Check if button should be considered a part of a real controller
 *     axis. Needed for some dialogs so the program won't have to resort to
 *     type checking.
 * @return Status of being part of a real controller axis
 */
bool JoyAxisButton::isPartRealAxis() { return true; }

double JoyAxisButton::getAccelerationDistance() { return m_axis->getRawDistance(m_axis->getCurrentThrottledValue()); }

double JoyAxisButton::getLastAccelerationDistance() { return m_axis->getRawDistance(m_axis->getLastKnownThrottleValue()); }

double JoyAxisButton::getLastMouseDistanceFromDeadZone()
{
    double distance = 0.0;

    if (m_axis->getAxisButtonByValue(m_axis->getLastKnownThrottleValue()) == this)
    {
        distance = m_axis->getDistanceFromDeadZone(m_axis->getLastKnownThrottleValue());
    }

    return distance;
}

JoyAxis *JoyAxisButton::getAxis() const { return m_axis; }
