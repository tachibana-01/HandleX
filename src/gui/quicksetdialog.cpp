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

#include "quicksetdialog.h"
#include "ui_quicksetdialog.h"

#include "buttoneditdialog.h"
#include "inputdevice.h"
#include "inputinspection.h"
#include "joybuttontypes/joycontrolstickbutton.h"
#include "joybuttontypes/joydpadbutton.h"
#include "joycontrolstick.h"
#include "joydpad.h"
#include "setjoystick.h"
#include "uihelpers/buttoneditdialoghelper.h"
#include "vdpad.h"

#include <QDebug>
#include <QHash>
#include <QHashIterator>
#include <QLabel>
#include <QWidget>

QuickSetDialog::QuickSetDialog(InputDevice *joystick, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::QuickSetDialog)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    this->joystick = joystick;
    this->currentButtonDialog = nullptr;

    setWindowTitle(tr("Quick Set %1").arg(joystick->getName()));

    SetJoystick *currentset = joystick->getActiveSetJoystick();
    inspection = InputInspection::acquire(currentset);
    connect(joystick, &InputDevice::destroyed, this, &QDialog::reject);

    QString temp = ui->joystickDialogLabel->text();
    temp = temp.arg(joystick->getSDLName()).arg(joystick->getName());
    ui->joystickDialogLabel->setText(temp);

    connectSticksForDialog(currentset);
    connectAxesForDialog(currentset);
    connectDpadForDialog(currentset);
    connectVDpadForDialog(currentset);
    connectBtnForDialog(currentset);

    connect(this, &QuickSetDialog::finished, this, &QuickSetDialog::restoreJoystickState);
}

QuickSetDialog::QuickSetDialog(InputDevice *joystick, ButtonEditDialogHelper *helper, const char *invokeString, int code,
                               int alias, int index, JoyButtonSlot::JoySlotInputAction mode, bool withClear, bool withTrue,
                               QWidget *parent)
    : QuickSetDialog(joystick, parent)
{
    this->invokeString = invokeString;
    this->code = code;
    this->alias = alias;
    this->index = index;
    this->mode = mode;
    this->withClear = withClear;
    this->withTrue = withTrue;
    this->helper = helper;
    setWindowModality(Qt::WindowModal);
}

void QuickSetDialog::connectSticksForDialog(SetJoystick *currentset)
{
    QListIterator<JoyControlStick *> sticksList = currentset->getSticks().values();

    while (sticksList.hasNext())
    {
        JoyControlStick *stick = sticksList.next();
        QHash<JoyControlStick::JoyStickDirections, JoyControlStickButton *> *stickButtons = stick->getButtons();
        QHashIterator<JoyControlStick::JoyStickDirections, JoyControlStickButton *> iter(*stickButtons);

        while (iter.hasNext())
        {
            JoyControlStickButton *stickbutton = iter.next().value();

            if (stick->getJoyMode() != JoyControlStick::EightWayMode)
            {
                if ((stickbutton->getJoyNumber() != static_cast<int>(JoyControlStick::StickLeftUp)) &&
                    (stickbutton->getJoyNumber() != static_cast<int>(JoyControlStick::StickRightUp)) &&
                    (stickbutton->getJoyNumber() != static_cast<int>(JoyControlStick::StickLeftDown)) &&
                    (stickbutton->getJoyNumber() != static_cast<int>(JoyControlStick::StickRightDown)))
                {
                    connect(stickbutton, &JoyControlStickButton::clicked, this,
                            [this, btn=QPointer(stickbutton)] { if (btn && inspection) showStickButtonDialog(btn); });
                }
            } else
            {
                connect(stickbutton, &JoyControlStickButton::clicked, this,
                        [this, btn=QPointer(stickbutton)] { if (btn && inspection) showStickButtonDialog(btn); });
            }
        }
    }
}

void QuickSetDialog::connectAxesForDialog(SetJoystick *currentset)
{
    QListIterator<JoyAxis *> axesList = currentset->getAxes()->values();

    while (axesList.hasNext())
    {
        JoyAxis *axis = axesList.next();

        if (!axis->isPartControlStick() && axis->hasControlOfButtons())
        {
            JoyAxisButton *naxisbutton = axis->getNAxisButton();
            JoyAxisButton *paxisbutton = axis->getPAxisButton();

            connect(naxisbutton, &JoyAxisButton::clicked, this,
                    [this, btn=QPointer(naxisbutton)] { if (btn && inspection) showAxisButtonDialog(btn); });

            connect(paxisbutton, &JoyAxisButton::clicked, this,
                    [this, btn=QPointer(paxisbutton)] { if (btn && inspection) showAxisButtonDialog(btn); });
        }
    }
}

void QuickSetDialog::connectDpadForDialog(SetJoystick *currentset)
{
    QListIterator<JoyDPad *> dpadsList = currentset->getHats().values();

    while (dpadsList.hasNext())
    {
        JoyDPad *dpad = dpadsList.next();
        QHash<int, JoyDPadButton *> *dpadbuttons = dpad->getButtons();
        QHashIterator<int, JoyDPadButton *> iter(*dpadbuttons);

        while (iter.hasNext())
        {
            JoyDPadButton *dpadbutton = iter.next().value();

            if (dpad->getJoyMode() != JoyDPad::EightWayMode)
            {
                if ((dpadbutton->getJoyNumber() != JoyDPadButton::DpadLeftUp) &&
                    (dpadbutton->getJoyNumber() != JoyDPadButton::DpadRightUp) &&
                    (dpadbutton->getJoyNumber() != JoyDPadButton::DpadLeftDown) &&
                    (dpadbutton->getJoyNumber() != JoyDPadButton::DpadRightDown))
                {
                    connect(dpadbutton, &JoyDPadButton::clicked, this,
                            [this, btn=QPointer(dpadbutton)] { if (btn && inspection) showDPadButtonDialog(btn); });
                }
            } else
            {
                connect(dpadbutton, &JoyDPadButton::clicked, this, [this, btn=QPointer(dpadbutton)] { if (btn && inspection) showDPadButtonDialog(btn); });
            }
        }
    }
}

void QuickSetDialog::connectVDpadForDialog(SetJoystick *currentset)
{
    QListIterator<VDPad *> vdpadsList = currentset->getVdpads().values();

    while (vdpadsList.hasNext())
    {
        VDPad *dpad = vdpadsList.next();

        if (dpad != nullptr)
        {
            QHash<int, JoyDPadButton *> *dpadbuttons = dpad->getButtons();
            QHashIterator<int, JoyDPadButton *> iter(*dpadbuttons);

            while (iter.hasNext())
            {
                JoyDPadButton *dpadbutton = iter.next().value();

                if (dpad->getJoyMode() != JoyDPad::EightWayMode)
                {
                    if ((dpadbutton->getJoyNumber() != JoyDPadButton::DpadLeftUp) &&
                        (dpadbutton->getJoyNumber() != JoyDPadButton::DpadRightUp) &&
                        (dpadbutton->getJoyNumber() != JoyDPadButton::DpadLeftDown) &&
                        (dpadbutton->getJoyNumber() != JoyDPadButton::DpadRightDown))
                    {
                        connect(dpadbutton, &JoyDPadButton::clicked, this,
                                [this, btn=QPointer(dpadbutton)] { if (btn && inspection) showDPadButtonDialog(btn); });
                    }
                } else
                {
                    connect(dpadbutton, &JoyDPadButton::clicked, this,
                            [this, btn=QPointer(dpadbutton)] { if (btn && inspection) showDPadButtonDialog(btn); });
                }
            }
        }
    }
}

void QuickSetDialog::connectBtnForDialog(SetJoystick *currentset)
{
    QListIterator<JoyButton *> btnsList = currentset->getButtons().values();

    while (btnsList.hasNext())
    {
        JoyButton *button = btnsList.next();

        if ((button != nullptr) && !button->isPartVDPad())
        {
            connect(button, &JoyButton::clicked, this, [this, btn=QPointer(button)] { if (btn && inspection) showButtonDialog(btn); });
        }
    }
}

QuickSetDialog::~QuickSetDialog() { delete ui; }

void QuickSetDialog::invokeMethodLastBtn(JoyButton *lastJoyBtn, Qt::ConnectionType connTypeForAlias,
                                         Qt::ConnectionType connTypeForNothing, Qt::ConnectionType connTypeForAll,
                                         bool possibleAxisAction)
{
    if (possibleAxisAction && !lastJoyBtn)
        lastJoyBtn = qobject_cast<JoyAxisButton *>(sender());
    if (!inspection || !inspection->ownsLayer(lastJoyBtn)) return;
    lastButton = lastJoyBtn;
    if (!invokeString) return;

    if (lastButton != nullptr)
    {
        auto *assignment = new ButtonEditDialogHelper(lastButton.data());
        assignment->moveToThread(lastButton->thread());

        if (withClear)
            QMetaObject::invokeMethod(lastButton, "clearSlotsEventReset", Q_ARG(bool, withTrue));

        // when alias exists but not index
        if ((alias != -1) && (index == -1))
        {
            QMetaObject::invokeMethod(assignment, invokeString, connTypeForAlias, Q_ARG(int, code), Q_ARG(int, alias),
                                      Q_ARG(JoyButtonSlot::JoySlotInputAction, mode));

            // when alias doesn't exists and index too
        } else if ((alias == -1) && (index == -1))
        {
            QMetaObject::invokeMethod(assignment, invokeString, connTypeForNothing, Q_ARG(int, code),
                                      Q_ARG(JoyButtonSlot::JoySlotInputAction, mode));

            // when all exist (code, alias, index)
        } else
        {
            QMetaObject::invokeMethod(assignment, invokeString, connTypeForAll, Q_ARG(int, code), Q_ARG(int, alias),
                                      Q_ARG(int, index), Q_ARG(JoyButtonSlot::JoySlotInputAction, mode));
        }
        assignment->deleteLater();
    }
}

void QuickSetDialog::showAxisButtonDialog(JoyAxisButton *joybtn)
{
    invokeMethodLastBtn(joybtn, Qt::QueuedConnection, Qt::QueuedConnection, Qt::QueuedConnection);

    this->close();
}

void QuickSetDialog::showButtonDialog(JoyButton *joybtn)
{
    invokeMethodLastBtn(joybtn, Qt::QueuedConnection, Qt::QueuedConnection, Qt::QueuedConnection);

    this->close();
}

void QuickSetDialog::showStickButtonDialog(JoyControlStickButton *joyctrlstickbtn)
{
    invokeMethodLastBtn(joyctrlstickbtn, Qt::QueuedConnection, Qt::QueuedConnection, Qt::QueuedConnection, true);

    this->close();
}

void QuickSetDialog::showDPadButtonDialog(JoyDPadButton *joydpadbtn)
{
    invokeMethodLastBtn(joydpadbtn, Qt::QueuedConnection, Qt::QueuedConnection, Qt::BlockingQueuedConnection);

    this->close();
}

void QuickSetDialog::restoreJoystickState() { inspection.clear(); }

JoyButton *QuickSetDialog::getLastPressedButton() const { return lastButton; }

InputDevice *QuickSetDialog::getJoystick() const { return joystick; }

QDialog *QuickSetDialog::getCurrentButtonDialog() const { return currentButtonDialog; }

const char *QuickSetDialog::getInvokeString() const { return invokeString; }

ButtonEditDialogHelper *QuickSetDialog::getHelper() const { return helper; }

JoyButtonSlot::JoySlotInputAction QuickSetDialog::getMode() const { return mode; }
