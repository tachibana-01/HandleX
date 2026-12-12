// SPDX-License-Identifier: GPL-3.0-or-later
// HandleX 006. Properties and Quick Set listen to physical input without
// emitting the mappings they inspect. Only the last listener restores them.
#pragma once
#include "hxui.h"
#include "inputdevice.h"
#include "setjoystick.h"
#include "joybuttontypes/joybutton.h"
#include <QSharedPointer>

class InputInspection
{
    QPointer<InputDevice> device;
    QPointer<SetJoystick> layer;
    QList<QPointer<JoyButton>> mutedHere;

    explicit InputInspection(SetJoystick *set) : device(set->getInputDevice()), layer(set)
    {
        // The controls and their release timers live on the input thread.
        HX::run(layer, [this] {
            for (JoyButton *button : layer->findChildren<JoyButton *>())
            {
                if (button->getIgnoreEventState()) continue;
                mutedHere.append(button);
                button->setIgnoreEventState(true);
            }
            layer->release();
            for (const auto &button : mutedHere)
                if (button) button->eventReset();
            if (device) device->resetButtonDownCount();
        });
    }

  public:
    static QSharedPointer<InputInspection> acquire(SetJoystick *set)
    {
        if (!set) return {};
        // Accessed only by the GUI. The registry does not keep a layer alive.
        static QHash<SetJoystick *, QWeakPointer<InputInspection>> inspections;
        for (auto i = inspections.begin(); i != inspections.end(); )
            i = i.value().isNull() ? inspections.erase(i) : ++i;
        auto current = inspections.value(set).toStrongRef();
        if (current && current->layer == set) return current;
        QSharedPointer<InputInspection> result(new InputInspection(set));
        inspections.insert(set, result.toWeakRef());
        return result;
    }

    bool ownsLayer(JoyButton *button) const
    {
        return device && layer && button && layer == device->getActiveSetJoystick() && layer == button->getParentSet();
    }

    ~InputInspection()
    {
        if (!device || !layer) return;
        HX::run(layer, [this] {
            if (device && device->getActiveSetJoystick() == layer) layer->release();
            for (const auto &button : mutedHere)
                if (button) button->setIgnoreEventState(false);
        });
    }
};
