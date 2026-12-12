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

#include "joystickstatuswindow.h"
#include "ui_joystickstatuswindow.h"

#include "common.h"
#include "globalvariables.h"
#include "inputinspection.h"
#include "hxpad.h"
#include "gamecontroller/gamecontroller.h"
#include "inputdevice.h"
#include "joybuttonstatusbox.h"
#include "joybuttontypes/joydpadbutton.h"
#include "joydpad.h"
#include "joysensor.h"

#include <QDebug>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QSpacerItem>
#include <QVBoxLayout>
#include <QWidget>

JoystickStatusWindow::JoystickStatusWindow(InputDevice *joystick, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::JoystickStatusWindow)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    this->joystick = joystick;
    auto *controller=qobject_cast<GameController *>(joystick);
    auto *notice=HX::label("",13,600,HX::blue);
    auto showLink=[source=QPointer<InputDevice>(joystick),notice]{
        if(!source)return;
        const bool signal=source->reportStreamActive();
        const auto prefix=signal?(source->hasReportStreamStatus()?"输入信号正常":"手柄已识别"):"未收到输入，正在自动重连";
        const QString info=QString(prefix)+"　·　检查时暂停键鼠输出，关闭后回到之前的状态。";
        if(notice->text()==info)return;
        notice->setText(info);
        notice->setStyleSheet(QString("border-radius:7px;padding:10px;")+
            (signal?"background:#E6EEFF;color:#2A51B7;":"background:#FFF0DE;color:#96510A;"));
    };
    showLink();
    connect(joystick,&InputDevice::reportStreamHeartbeat,notice,showLink,Qt::QueuedConnection);
    ui->verticalLayout_11->insertWidget(0,notice);
    ui->groupBox->setMaximumWidth(325);
    ui->axesScrollArea->setMinimumSize(324,144);
    ui->buttonsScrollArea->setMinimumSize(324,142);
    setMinimumWidth(718);
    const bool wolf=controller&&joystick->getSDLName().contains("Direwolf 4",Qt::CaseInsensitive);
    if(controller){
        ui->label_6->setText("按键通道（— 表示无独立输入）");
        ui->label_8->setText("独立方向帽数量");
        ui->sdlcontrollerHeaderLabel->setText("已使用标准手柄布局");
        ui->buttonsGroupBox->setTitle("按键 · 按下时亮起");
        ui->axesGroupBox->setTitle("摇杆和扳机 · 实时数值");
    }

    PadderCommon::inputDaemonMutex.lock();

    setWindowTitle(tr("%1 (#%2) Properties").arg(joystick->getSDLName()).arg(joystick->getRealJoyNumber()));

    SDL_JoystickPowerLevel powerLevel = SDL_JoystickCurrentPowerLevel(joystick->getJoyHandle());

    switch (powerLevel)
    {
    case SDL_JOYSTICK_POWER_EMPTY:

        ui->batteryValueLabel->setText(tr("Empty"));
        break;

    case SDL_JOYSTICK_POWER_LOW:

        ui->batteryValueLabel->setText(tr("Low"));
        break;

    case SDL_JOYSTICK_POWER_MEDIUM:

        ui->batteryValueLabel->setText(tr("Medium"));
        break;

    case SDL_JOYSTICK_POWER_FULL:
    case SDL_JOYSTICK_POWER_MAX:

        ui->batteryValueLabel->setText(tr("Full"));
        break;

    case SDL_JOYSTICK_POWER_UNKNOWN:

        ui->batteryValueLabel->setText(tr("Unknown"));
        break;

    case SDL_JOYSTICK_POWER_WIRED:

        ui->batteryValueLabel->setText(tr("Wired"));
        break;

    default:

        ui->batteryValueLabel->setText(tr("Different: %1").arg(powerLevel));
        WARN() << "Unknown battery level:" << powerLevel;
        break;
    }

    ui->joystickNameLabel->setText(joystick->getSDLName());
    ui->joystickNumberLabel->setText(QString::number(joystick->getRealJoyNumber()));
    ui->joystickAxesLabel->setText(QString::number(joystick->getNumberRawAxes()));
    ui->joystickButtonsLabel->setText(QString::number(joystick->getNumberRawButtons()));
    ui->joystickHatsLabel->setText(QString::number(joystick->getNumberRawHats()));

    if (joystick->hasRawSensor(ACCELEROMETER) && joystick->hasRawSensor(GYROSCOPE))
        ui->joystickSensorsLabel->setText(tr("Accelerometer + Gyroscope"));
    else if (joystick->hasRawSensor(ACCELEROMETER))
        ui->joystickSensorsLabel->setText(tr("Accelerometer"));
    else if (joystick->hasRawSensor(GYROSCOPE))
        ui->joystickSensorsLabel->setText(tr("Gyroscope"));
    else
        ui->joystickSensorsLabel->setText(tr("None"));

    QPointer<SetJoystick> monitoredSet = joystick->getActiveSetJoystick();

    QVBoxLayout *axesBox = new QVBoxLayout();
    axesBox->setSpacing(4);
    for (int i = 0; i < joystick->getNumberAxes(); i++)
    {
        JoyAxis *axis = joystick->getActiveSetJoystick()->getJoyAxis(i);

        if (axis != nullptr)
        {
            QHBoxLayout *hbox = new QHBoxLayout();

            QLabel *axisLabel = new QLabel();
            const QStringList names={"左摇杆 · 水平","左摇杆 · 垂直","右摇杆 · 水平","右摇杆 · 垂直","LT 左扳机","RT 右扳机"};
            axisLabel->setText(controller?names.value(i,tr("Axis %1").arg(axis->getRealJoyIndex())):tr("Axis %1").arg(axis->getRealJoyIndex()));
            if(controller)axisLabel->setMinimumWidth(95);
            QProgressBar *axisBar = new QProgressBar();
            axisBar->setMinimum(controller&&i>=4?0:GlobalVariables::JoyAxis::AXISMIN);
            axisBar->setMaximum(GlobalVariables::JoyAxis::AXISMAX);
            axisBar->setFormat("%v");
            axisBar->setValue(axis->getCurrentRawValue());
            hbox->addWidget(axisLabel);
            hbox->addWidget(axisBar);
            hbox->addSpacing(10);
            axesBox->addLayout(hbox);

            connect(axis, &JoyAxis::moved, axisBar, &QProgressBar::setValue);
        }
    }

    axesBox->setContentsMargins(4,3,4,3);
    ui->axesScrollArea->widget()->setLayout(axesBox);

    QGridLayout *buttonsGrid = new QGridLayout();
    buttonsGrid->setContentsMargins(4,3,4,3);
    buttonsGrid->setSpacing(5);

    int currentRow = 0;
    int currentColumn = 0;
    for (int i = 0; i < joystick->getNumberButtons(); i++)
    {
        JoyButton *button = joystick->getActiveSetJoystick()->getJoyButton(i);
        if (button != nullptr)
        {
            JoyButtonStatusBox *statusbox = new JoyButtonStatusBox(button);
            statusbox->setAutoDefault(false);
            statusbox->setFocusPolicy(Qt::NoFocus);
            statusbox->setAttribute(Qt::WA_TransparentForMouseEvents);
            statusbox->setMinimumSize(42,28);
            statusbox->setStyleSheet("QPushButton{background:#F1F5FC;color:#344561;"
                "border:1px solid #D4DFEF;border-radius:6px;padding:0;min-height:25px;}"
                "QPushButton[isflashing=true]{background:#2761DD;color:white;border-color:#2761DD;}"
                "QPushButton:disabled{background:#F5F6FA;color:#9AA8BB;border-color:#EBEFFF;}");
            if(controller){
                if(i<HX::M1 || (wolf&&i<=HX::Fn)){
                    if(!HX::names.value(i).isEmpty())statusbox->setText(HX::names.value(i));
                }
                if(controller->getJoyHandle()&&controller->getBindForButton(i).bindType==SDL_CONTROLLER_BINDTYPE_NONE){
                    statusbox->setText("—");statusbox->setEnabled(false);
                }
            }
            statusbox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

            buttonsGrid->addWidget(statusbox, currentRow, currentColumn);
            currentColumn++;
            if (currentColumn >= 6)
            {
                currentRow++;
                currentColumn = 0;
            }
        }
    }

    ui->buttonsScrollArea->widget()->setLayout(buttonsGrid);
    ui->hatsGroupBox->setVisible(joystick->getNumberHats()>0);
    ui->sensorsGroupBox->setVisible(joystick->hasSensor(ACCELEROMETER)||joystick->hasSensor(GYROSCOPE));

    QVBoxLayout *hatsBox = new QVBoxLayout();
    hatsBox->setSpacing(4);
    for (int i = 0; i < joystick->getNumberHats(); i++)
    {
        JoyDPad *dpad = joystick->getActiveSetJoystick()->getJoyDPad(i);
        if (dpad != nullptr)
        {
            QHBoxLayout *hbox = new QHBoxLayout();

            QLabel *dpadLabel = new QLabel();
            dpadLabel->setText(tr("Hat %1").arg(dpad->getRealJoyNumber()));
            QProgressBar *dpadBar = new QProgressBar();
            dpadBar->setMinimum(JoyDPadButton::DpadCentered);
            dpadBar->setMaximum(JoyDPadButton::DpadLeftDown);
            dpadBar->setFormat("%v");
            dpadBar->setValue(dpad->getCurrentDirection());
            hbox->addWidget(dpadLabel);
            hbox->addWidget(dpadBar);
            hbox->addSpacing(10);
            hatsBox->addLayout(hbox);

            connect(dpad, &JoyDPad::active, dpadBar, &QProgressBar::setValue);
            connect(dpad, &JoyDPad::released, dpadBar, &QProgressBar::setValue);
        }
    }

    hatsBox->addSpacerItem(new QSpacerItem(20, 20, QSizePolicy::Preferred, QSizePolicy::Fixed));

    if (ui->hatsGroupBox->layout())
    {
        delete ui->hatsGroupBox->layout();
    }

    ui->hatsGroupBox->setLayout(hatsBox);

    QVBoxLayout *sensorsBox = new QVBoxLayout();
    sensorsBox->setSpacing(4);

    for (int i = 0; i < SENSOR_COUNT; ++i)
    {
        JoySensorType type = static_cast<JoySensorType>(i);
        JoySensor *sensor = joystick->getActiveSetJoystick()->getSensor(type);
        QProgressBar **axes;
        if (type == ACCELEROMETER)
            axes = m_accel_axes;
        else
            axes = m_gyro_axes;

        if (sensor != nullptr)
        {
            for (int i = 0; i < 3; ++i)
            {
                QHBoxLayout *hbox = new QHBoxLayout();

                QLabel *axisLabel = new QLabel();
                axes[i] = new QProgressBar();
                if (type == ACCELEROMETER)
                {
                    axes[i]->setMinimum(GlobalVariables::JoySensor::ACCEL_MIN * 1000);
                    axes[i]->setMaximum(GlobalVariables::JoySensor::ACCEL_MAX * 1000);
                } else
                {
                    axes[i]->setMinimum(GlobalVariables::JoySensor::GYRO_MIN * 1000);
                    axes[i]->setMaximum(GlobalVariables::JoySensor::GYRO_MAX * 1000);
                }
                axes[i]->setFormat("%v");
                if (i == 0)
                {
                    axisLabel->setText(QString("%1 X").arg(sensor->sensorTypeName()));
                    axes[i]->setValue(sensor->getXCoordinate());
                } else if (i == 1)
                {
                    axisLabel->setText(QString("%1 Y").arg(sensor->sensorTypeName()));
                    axes[i]->setValue(sensor->getYCoordinate());
                } else
                {
                    axisLabel->setText(QString("%1 Z").arg(sensor->sensorTypeName()));
                    axes[i]->setValue(sensor->getZCoordinate());
                }
                hbox->addWidget(axisLabel);
                hbox->addWidget(axes[i]);
                hbox->addSpacing(10);
                sensorsBox->addLayout(hbox);
            }

            if (type == ACCELEROMETER)
            {
                connect(sensor, &JoySensor::moved, this, &JoystickStatusWindow::updateAccelerometerValues);
            } else
            {
                connect(sensor, &JoySensor::moved, this, &JoystickStatusWindow::updateGyroscopeValues);
            }
        }
    }

    sensorsBox->addSpacerItem(new QSpacerItem(20, 20, QSizePolicy::Preferred, QSizePolicy::Fixed));
    ui->sensorsGroupBox->setLayout(sensorsBox);

    //    QString guidString = joystick->getGUIDString();
    //    if (!guidString.isEmpty())
    //    {
    //        ui->guidHeaderLabel->show();
    //        ui->guidLabel->setText(guidString);
    //        ui->guidLabel->show();
    //    }
    //    else
    //    {
    //        ui->guidHeaderLabel->hide();
    //        ui->guidLabel->hide();
    //    }

    QString uniqueString = joystick->getUniqueIDString();

    if (!uniqueString.isEmpty())
    {
        ui->guidHeaderLabel->show();
        ui->guidLabel->setText(uniqueString);
        ui->guidLabel->setFont(HX::font(11,400,true));
        ui->guidLabel->setMargin(3);
        ui->guidLabel->setToolTip(uniqueString);
        ui->guidHeaderLabel->setText("设备标识");
        ui->guidLabel->show();
    } else
    {
        ui->guidHeaderLabel->hide();
        ui->guidLabel->hide();
    }

    QString usingGameController = tr("No");
    if (joystick->isGameController())
    {
        usingGameController = tr("Yes");
    }

    ui->sdlGameControllerLabel->setText(usingGameController);

    PadderCommon::inputDaemonMutex.unlock();

    connect(joystick, &InputDevice::destroyed, this, &JoystickStatusWindow::obliterate);
    connect(this, &JoystickStatusWindow::finished, this, &JoystickStatusWindow::restoreButtonStates);

    inspection = InputInspection::acquire(monitoredSet);
}

JoystickStatusWindow::~JoystickStatusWindow()
{
    // Parent destruction does not emit QDialog::finished.
    restoreButtonStates();
    delete ui;
}

void JoystickStatusWindow::restoreButtonStates() { inspection.clear(); }

void JoystickStatusWindow::obliterate() { this->done(QDialogButtonBox::DestructiveRole); }

/**
 * @brief Accelerometer "moved" event handler
 *  Updates raw accelerometer values on the screen.
 */
void JoystickStatusWindow::updateAccelerometerValues(float valueX, float valueY, float valueZ)
{
    m_accel_axes[0]->setValue(valueX * 1000);
    m_accel_axes[1]->setValue(valueY * 1000);
    m_accel_axes[2]->setValue(valueZ * 1000);
}

/**
 * @brief Gyroscope "moved" event handler
 *  Updates raw gyroscope values on the screen.
 */
void JoystickStatusWindow::updateGyroscopeValues(float valueX, float valueY, float valueZ)
{
    m_gyro_axes[0]->setValue(JoySensor::radToDeg(valueX) * 1000);
    m_gyro_axes[1]->setValue(JoySensor::radToDeg(valueY) * 1000);
    m_gyro_axes[2]->setValue(JoySensor::radToDeg(valueZ) * 1000);
}

InputDevice *JoystickStatusWindow::getJoystick() const { return joystick; }
