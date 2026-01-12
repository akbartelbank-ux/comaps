#include "qt/routing_settings_dialog.hpp"

#include "map/framework.hpp"

#include "routing/router.hpp"

#include "platform/settings.hpp"

#include "base/string_utils.hpp"

#include <QtGui/QIntValidator>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>

namespace qt
{
namespace
{
char constexpr kDelim[] = " ,\t";

// map preferences
std::string const kPrefsVehicleType = "prefs:vehicle_type";
std::string const kPrefsEngineType = "prefs:engine_type";

// routing settings
std::string const kShowTurnsSettings = "show_turns_desktop";
std::string const kUseDebugGuideSettings = "use_debug_guide_desktop";
std::string const kUseCachedRoutingSettings = "use_cached_settings_desktop";
std::string const kStartCoordsCachedSettings = "start_coords_desktop";
std::string const kFinishCoordsCachedSettings = "finish_coords_desktop";
std::string const kRouterTypeCachedSettings = "router_type_desktop";

int constexpr DefaultRouterIndex()
{
  // Car router by default.
  return static_cast<int>(routing::RouterType::Vehicle);
}
}  // namespace

// static
bool RoutingSettings::TurnsEnabled()
{
  bool enabled = false;
  if (settings::Get(kShowTurnsSettings, enabled))
    return enabled;

  return false;
}

// static
bool RoutingSettings::UseDebugGuideTrack()
{
  bool enabled = false;
  if (settings::Get(kUseDebugGuideSettings, enabled))
    return enabled;

  return false;
}

// static
std::optional<ms::LatLon> RoutingSettings::GetCoordsFromString(std::string const & input)
{
  ms::LatLon coords;
  strings::SimpleTokenizer iter(input, kDelim);
  if (iter && strings::to_double(*iter, coords.m_lat))
  {
    ++iter;
    if (iter && strings::to_double(*iter, coords.m_lon))
      return coords;
  }
  return {};
}

// static
std::optional<ms::LatLon> RoutingSettings::GetCoords(bool start)
{
  std::string input;
  settings::TryGet(start ? kStartCoordsCachedSettings : kFinishCoordsCachedSettings, input);
  return GetCoordsFromString(input);
}

// static
void RoutingSettings::LoadSession(Framework & framework)
{
  bool enable = false;
  settings::TryGet(kUseCachedRoutingSettings, enable);
  if (enable)
  {
    int routerType = DefaultRouterIndex();
    settings::TryGet(kRouterTypeCachedSettings, routerType);
    framework.GetRoutingManager().SetRouter(static_cast<routing::RouterType>(routerType));
  }
  else
  {
    settings::Delete(kUseCachedRoutingSettings);
    settings::Delete(kShowTurnsSettings);
    settings::Delete(kUseDebugGuideSettings);
    settings::Delete(kStartCoordsCachedSettings);
    settings::Delete(kFinishCoordsCachedSettings);
    settings::Delete(kRouterTypeCachedSettings);
  }
}

RoutingSettings::RoutingSettings(QWidget * parent, Framework & framework) : QDialog(parent), m_framework(framework)
{
  setWindowTitle("Preferences");
  QVBoxLayout * layout = new QVBoxLayout(this);

  {
    QGroupBox * box = new QGroupBox("Map preferences", this);

    auto vehicleLabel = new QLabel("Select your vehicle type:");
    m_vehicleType = new QComboBox(box);
    m_vehicleType->addItem("Any", "");
    m_vehicleType->addItem("Car", "motorcar");
    m_vehicleType->addItem("Motorcycle", "motorcycle");
    m_vehicleType->addItem("Bicycle", "bicycle");
    m_vehicleType->addItem("None", "none");

    auto engineLabel = new QLabel("Select your engine type:");
    m_engineType = new QComboBox(box);
    m_engineType->addItem("Any", "");
    m_engineType->addItem("Electric", "ev");
    m_engineType->addItem("Plug-in Hybrid", "phev");
    m_engineType->addItem("Combustion", "ice");

    QObject::connect(m_vehicleType, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     &RoutingSettings::UpdateControlsState);


    QVBoxLayout * vbox = new QVBoxLayout;
    vbox->addWidget(vehicleLabel);
    vbox->addWidget(m_vehicleType);
    vbox->addWidget(engineLabel);
    vbox->addWidget(m_engineType);
    box->setLayout(vbox);
    layout->addWidget(box);
  }

  {
    QGroupBox * box = new QGroupBox("Routing options", this);

    QFormLayout * form = new QFormLayout(box);

    auto const addCoordLine = [&](char const * title, bool isStart)
    {
      QLineEdit * lineEdit = new QLineEdit(box);
      if (isStart)
        m_startInput = lineEdit;
      else
        m_finishInput = lineEdit;

      std::string defaultText;
      settings::TryGet(isStart ? kStartCoordsCachedSettings : kFinishCoordsCachedSettings, defaultText);

      lineEdit->setText(defaultText.c_str());
      form->addRow(title, lineEdit);
    };
    addCoordLine("Start coords (lat, lon)", true);
    addCoordLine("Finish coords (lat, lon)", false);

    using namespace routing;
    m_routerType = new QComboBox(box);
    m_routerType->insertItem(static_cast<int>(RouterType::Vehicle), "car");
    m_routerType->insertItem(static_cast<int>(RouterType::Pedestrian), "pedestrian");
    m_routerType->insertItem(static_cast<int>(RouterType::Bicycle), "bicycle");
    m_routerType->insertItem(static_cast<int>(RouterType::Transit), "transit");
    m_routerType->insertItem(static_cast<int>(RouterType::Ruler), "ruler");
    form->addRow("Choose router:", m_routerType);

    m_showTurnsCheckbox = new QCheckBox({}, box);
    form->addRow("Show turns:", m_showTurnsCheckbox);

    m_useDebugGuideCheckbox = new QCheckBox({}, box);
    form->addRow("Use debug guide track:", m_useDebugGuideCheckbox);

    box->setLayout(form);
    layout->addWidget(box);
  }

  {
    m_saveSessionCheckbox = new QCheckBox("Save these settings for the next app session", this);
    layout->addWidget(m_saveSessionCheckbox);
  }

  {
    auto * buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, this);
    QObject::connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    QObject::connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addWidget(buttonBox);
  }

  LoadSettings();
}

void RoutingSettings::ShowMessage(std::string const & message)
{
  QMessageBox msgBox;
  msgBox.setText(message.c_str());
  msgBox.exec();
}

bool RoutingSettings::ValidateAndSaveCoordsFromInput()
{
  std::string startText = m_startInput->text().toStdString();
  strings::Trim(startText);
  std::string finishText = m_finishInput->text().toStdString();
  strings::Trim(finishText);

  if (!startText.empty() && !GetCoordsFromString(startText))
    return false;

  if (!finishText.empty() && !GetCoordsFromString(finishText))
    return false;

  settings::Set(kStartCoordsCachedSettings, startText);
  settings::Set(kFinishCoordsCachedSettings, finishText);
  return true;
}

bool RoutingSettings::SaveSettings()
{
  settings::Set(kPrefsVehicleType, m_vehicleType->currentData().toString().toStdString());
  settings::Set(kPrefsEngineType, m_engineType->currentData().toString().toStdString());

  settings::Set(kShowTurnsSettings, m_showTurnsCheckbox->isChecked());
  settings::Set(kUseDebugGuideSettings, m_useDebugGuideCheckbox->isChecked());
  settings::Set(kUseCachedRoutingSettings, m_saveSessionCheckbox->isChecked());
  settings::Set(kRouterTypeCachedSettings, m_routerType->currentIndex());

  return ValidateAndSaveCoordsFromInput();
}

void RoutingSettings::LoadSettings()
{
  std::string vehicleType;
  settings::TryGet(kPrefsVehicleType, vehicleType);
  int vehicleIndex = m_vehicleType->findData(QString::fromStdString(vehicleType));
  if (vehicleIndex != -1)
    m_vehicleType->setCurrentIndex(vehicleIndex);

  std::string engineType;
  settings::TryGet(kPrefsEngineType, engineType);
  int engineIndex = m_engineType->findData(QString::fromStdString(engineType));
  if (engineIndex != -1)
    m_engineType->setCurrentIndex(engineIndex);

  UpdateControlsState();

  std::string startCoordsText;
  settings::TryGet(kStartCoordsCachedSettings, startCoordsText);
  m_startInput->setText(startCoordsText.c_str());

  std::string finishCoordsText;
  settings::TryGet(kFinishCoordsCachedSettings, finishCoordsText);
  m_finishInput->setText(finishCoordsText.c_str());

  int routerType = DefaultRouterIndex();
  settings::TryGet(kRouterTypeCachedSettings, routerType);
  m_routerType->setCurrentIndex(routerType);

  bool showTurns = false;
  settings::TryGet(kShowTurnsSettings, showTurns);
  m_showTurnsCheckbox->setChecked(showTurns);

  bool useGuides = false;
  settings::TryGet(kUseDebugGuideSettings, useGuides);
  m_useDebugGuideCheckbox->setChecked(useGuides);

  bool saveSession = false;
  settings::TryGet(kUseCachedRoutingSettings, saveSession);
  m_saveSessionCheckbox->setChecked(saveSession);
}

void RoutingSettings::ShowModal()
{
  if (exec() != QDialog::Accepted)
    return;

  if (!SaveSettings())
  {
    ShowMessage("Bad start or finish coords input.");
    ShowModal();
    return;
  }

  int const routerType = m_routerType->currentIndex();
  m_framework.GetRoutingManager().SetRouter(static_cast<routing::RouterType>(routerType));
}

void RoutingSettings::UpdateControlsState()
{
  std::string const vehicleType = m_vehicleType->currentData().toString().toStdString();
  bool const isVehicleWithEngine = (vehicleType != "" && vehicleType != "bicycle" && vehicleType != "none");

  m_engineType->setEnabled(isVehicleWithEngine);
  if (!isVehicleWithEngine)
  {
    m_engineType->setCurrentIndex(0);
  }
}
}  // namespace qt
