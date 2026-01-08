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
std::string const kPrefsVegetarian = "prefs:vegetarian";
std::string const kPrefsVegan = "prefs:vegan";
std::string const kPrefsVehicleType = "prefs:vehicle_type";
std::string const kPrefsEngineType = "prefs:engine_type";
std::string const kPrefsConnectorType = "prefs:connector_type";
std::string const kPrefsMinChargingPower = "prefs:min_charging_power";
std::string const kPrefsFastChargingPower = "prefs:fast_charging_power";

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

    m_prefsVegetarian = new QCheckBox("Highlight vegetarian restaurants");
    m_prefsVegan = new QCheckBox("Highlight only vegan restaurants");

    auto vehicleLabel = new QLabel("Select your vehicle type:");
    m_vehicleType = new QComboBox(box);
    m_vehicleType->addItem("Any/none", "");
    m_vehicleType->addItem("Bicycle", "bicycle");
    m_vehicleType->addItem("Car", "car");
    m_vehicleType->addItem("Motorbike", "motorbike");
    m_vehicleType->addItem("Other", "other");

    auto engineLabel = new QLabel("Select your engine type:");
    m_engineType = new QComboBox(box);
    m_engineType->addItem("Any", "");
    m_engineType->addItem("Electric", "ev");
    m_engineType->addItem("Plug-in Hybrid", "phev");
    m_engineType->addItem("Combustion", "ice");
    m_engineType->addItem("Other", "other");

    QObject::connect(m_engineType, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                     &RoutingSettings::UpdateControlsState);

    auto connectorLabel = new QLabel("Select your connector type:");
    m_connectorType = new QComboBox(box);
    m_connectorType->addItem("Type2 CCS", "type2_ccs");
    m_connectorType->addItem("CHAdeMO", "chademo");
    m_connectorType->addItem("NACS", "nacs");

    auto minPowerLabel = new QLabel("");
    m_minChargingPower = new QSlider(Qt::Horizontal, box);
    m_minChargingPower->setMinimum(0);
    m_minChargingPower->setMaximum(200);
    m_minChargingPower->setSingleStep(10);
    m_minChargingPower->setTickPosition(QSlider::TicksBelow);
    m_minChargingPower->setValue(50);

    minPowerLabel->setText("Minimum charging power: " + QString::number(m_minChargingPower->value()) + "kW");

    QObject::connect(m_minChargingPower, &QSlider::valueChanged, this, [=] () {
      minPowerLabel->setText("Minimum charging power: " + QString::number(m_minChargingPower->value()) + "kW");
      if(m_minChargingPower->value() > m_fastChargingPower->value()) {
      m_fastChargingPower->setValue(m_minChargingPower->value());
      }
    });

    auto fastPowerLabel = new QLabel("");
    m_fastChargingPower = new QSlider(Qt::Horizontal, box);
    m_fastChargingPower->setMinimum(0);
    m_fastChargingPower->setMaximum(200);
    m_fastChargingPower->setSingleStep(10);
    m_fastChargingPower->setTickPosition(QSlider::TicksBelow);
    m_fastChargingPower->setValue(100);

    fastPowerLabel->setText("Fast charging power: " + QString::number(m_fastChargingPower->value()) + "kW");

    QObject::connect(m_fastChargingPower, &QSlider::valueChanged, this, [=] () {
      fastPowerLabel->setText("Fast charging power: " + QString::number(m_fastChargingPower->value()) + "kW");
      if(m_minChargingPower->value() > m_fastChargingPower->value()) {
      m_minChargingPower->setValue(m_fastChargingPower->value());
      }
    });


    QVBoxLayout * vbox = new QVBoxLayout;
    vbox->addWidget(m_prefsVegetarian);
    vbox->addWidget(m_prefsVegan);
    vbox->addWidget(vehicleLabel);
    vbox->addWidget(m_vehicleType);
    vbox->addWidget(engineLabel);
    vbox->addWidget(m_engineType);
    vbox->addWidget(connectorLabel);
    vbox->addWidget(m_connectorType);
    vbox->addWidget(minPowerLabel);
    vbox->addWidget(m_minChargingPower);
    vbox->addWidget(fastPowerLabel);
    vbox->addWidget(m_fastChargingPower);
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
  settings::Set(kPrefsVegetarian, m_prefsVegetarian->isChecked());
  settings::Set(kPrefsVegan, m_prefsVegan->isChecked());
  settings::Set(kPrefsVehicleType, m_vehicleType->currentData().toString().toStdString());
  settings::Set(kPrefsEngineType, m_engineType->currentData().toString().toStdString());
  settings::Set(kPrefsConnectorType, m_connectorType->currentData().toString().toStdString());
  // save the powers as double, to be compatible with the OSM socket power output type
  settings::Set(kPrefsMinChargingPower, static_cast<double>(m_minChargingPower->value()));
  settings::Set(kPrefsFastChargingPower, static_cast<double>(m_fastChargingPower->value()));

  settings::Set(kShowTurnsSettings, m_showTurnsCheckbox->isChecked());
  settings::Set(kUseDebugGuideSettings, m_useDebugGuideCheckbox->isChecked());
  settings::Set(kUseCachedRoutingSettings, m_saveSessionCheckbox->isChecked());
  settings::Set(kRouterTypeCachedSettings, m_routerType->currentIndex());

  return ValidateAndSaveCoordsFromInput();
}

void RoutingSettings::LoadSettings()
{
  bool prefsVegetarian = false;
  settings::TryGet(kPrefsVegetarian, prefsVegetarian);
  m_prefsVegetarian->setChecked(prefsVegetarian);

  bool prefsVegan = false;
  settings::TryGet(kPrefsVegan, prefsVegan);
  m_prefsVegan->setChecked(prefsVegan);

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

  std::string connectorType;
  settings::TryGet(kPrefsConnectorType, connectorType);
  int connectorIndex = m_connectorType->findData(QString::fromStdString(connectorType));
  if (connectorIndex != -1)
    m_connectorType->setCurrentIndex(connectorIndex);

  bool isSet;

  double minPower;
  isSet = settings::Get(kPrefsMinChargingPower, minPower);
  if (isSet) m_minChargingPower->setValue(std::round(minPower));

  double fastPower;
  isSet = settings::Get(kPrefsFastChargingPower, fastPower);
  if (isSet) m_fastChargingPower->setValue(std::round(fastPower));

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
  std::string const engineType = m_engineType->currentData().toString().toStdString();
  bool const isEvOrPhev = (engineType == "ev" || engineType == "phev");

  m_connectorType->setEnabled(isEvOrPhev);
  m_minChargingPower->setEnabled(isEvOrPhev);
  m_fastChargingPower->setEnabled(isEvOrPhev);
}
}  // namespace qt
