#include <MocapApi.h>
#include "unittest/test_with_memory_check.hpp"
#include <boost/asio.hpp>
#include <cassert>

using namespace MocapApi;
using address_v4 = boost::asio::ip::address_v4;

class pnlab_unittest
  : public TestWithMemoryCheck {
public:
  pnlab_unittest()
    : TestWithMemoryCheck()
    , _port(0)
    , _application()
    , _applicationHandle(0)
    , _sensorModule(nullptr) {
    auto err_ = MCPGetGenericInterface(IMCPApplication_Version,
      reinterpret_cast<void **>(&_application));
    assert(EMCPError::Error_None == err_);

    err_ = MCPGetGenericInterface(IMCPSensorModule_Version,
      reinterpret_cast<void **>(&_sensorModule));
    assert(EMCPError::Error_None == err_);
  }

  void configUDP(uint16_t port) {
    _port = port;
  }

  void configTCP(const char * ip, uint16_t port) {
    _tcp = std::make_unique<Tcp>();
    _tcp->_ip = ip;
    _tcp->_port = port;
  }

  void SetUp() override final {
    Test::SetUp();
  }

  void TearDown() override final {
    Test::TearDown();
  }

  void open() {
    auto err_ = _application->CreateApplication(&_applicationHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);

    IMCPSettings * settings_ = nullptr;
    err_ = MCPGetGenericInterface(IMCPSettings_Version,
      reinterpret_cast<void **>(&settings_));
    ASSERT_EQ(err_, EMCPError::Error_None);
    MCPSettingsHandle_t settingsHandle = 0;
    err_ = settings_->CreateSettings(&settingsHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);
    if ( nullptr != _tcp ) {
      settings_->SetSettingsTCP(_tcp->_ip.data(),
        _tcp->_port, settingsHandle);
    } else {
      settings_->SetSettingsUDP(_port, settingsHandle);
    }
    settings_->SetSettingsCalcData(settingsHandle);
    err_ = _application->SetApplicationSettings(settingsHandle, _applicationHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);
    err_ = settings_->DestroySettings(settingsHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);

    err_ = _application->OpenApplication(_applicationHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);
  }

  void pollNextEvent(std::vector<MCPEvent_t> & vEvents) {
  begin_proc:
    uint32_t unEvents = 0;
    auto err_ = _application->PollApplicationNextEvent(nullptr, &unEvents, _applicationHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);
    vEvents.resize(unEvents);
    err_ = _application->PollApplicationNextEvent(vEvents.data(), &unEvents, _applicationHandle);
    if ( err_ == EMCPError::Error_None ) {
      vEvents.resize(unEvents);
      return;
    } else if ( err_ == EMCPError::Error_InsufficientBuffer || err_ == EMCPError::Error_MoreEvent ) {
      goto begin_proc;
    } else {
      ASSERT_TRUE(false);
    }
  }

  void close() {
    auto err_ = _application->CloseApplication(_applicationHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);
    err_ = _application->DestroyApplication(_applicationHandle);
    ASSERT_EQ(err_, EMCPError::Error_None);
    _applicationHandle = 0;
  }

  void display(const MCPEvent_t & event) {
    switch ( event.eventType ) {
    case MCPEvent_SensorModulesUpdated:
      display(event.eventData.sensorModuleData,
        event.fTimestamp);
      break;
    case MCPEvent_Error:
      display(event.eventData.systemError,
        event.fTimestamp);
      break;
    case MCPEvent_AvatarUpdated:
    default:
      ASSERT_TRUE(false);
      break;
    }
  }

  void display(const MCPEvent_SystemError_t & system_error_,
    double fTimestamp) {

  }

  void displayModule(MCPSensorModuleHandle_t sensorModuleHandle) {
    {
      uint32_t hour, minute, second, millisecond;
      auto r = _sensorModule->GetSensorModulePostureTime(&hour, &minute, &second, &millisecond,
        sensorModuleHandle);
      if ( r == Error_None ) { 
        std::cout << std::setw(2) << hour << ":" << minute << ":" << second << ":" << std::setw(3)<< millisecond <<" ";
      }
    }
    {
      uint32_t hour, minute, second, frame, rate;
      auto r = _sensorModule->GetSensorModulePostureTimeCode(&hour, &minute, &second, &frame, &rate, sensorModuleHandle);
      if ( r == Error_None ) { 
        std::cout << std::setw(2) << hour << ":" << minute << ":" << second << ":" << std::setw(3) << frame;
      }
    }
    
    

    uint32_t sensorModuleId = 0;
    _sensorModule->GetSensorModuleId(&sensorModuleId, sensorModuleHandle);
    std::cout << "Sensor Module : " << sensorModuleId << ";";

    {
      float acc_x, acc_y, acc_z;
      EMCPError er = _sensorModule->GetSensorModuleAcceleratedVelocity(&acc_x, &acc_y, &acc_z, sensorModuleHandle);
      if ( er == EMCPError::Error_NoneMessage ) {
        std::cout << "acc : (" << "None" << ");";
      } else {
        ASSERT_EQ(er, EMCPError::Error_None);
        std::cout << "acc : (" << acc_x << "," << acc_y << "," << acc_z << ");";
      }
    }

    {
      float agv_x, agv_y, agv_z;
      EMCPError er = _sensorModule->GetSensorModuleAngularVelocity(&agv_x, &agv_y, &agv_z, sensorModuleHandle);
      if ( er == EMCPError::Error_NoneMessage ) {
        std::cout << "agv : (" << "None" << ");";
      } else {
        std::cout << "agv : (" << agv_x << "," << agv_y << "," << agv_z << ");";
        ASSERT_EQ(er, EMCPError::Error_None);
      }
    }


    {
      float pos_x, pos_y, pos_z, pos_w;
      EMCPError er = _sensorModule->GetSensorModulePosture(&pos_x, &pos_y, &pos_z, &pos_w, sensorModuleHandle);
      if ( er == EMCPError::Error_NoneMessage ) {
        std::cout << "pos : (" << "None" << ");";
      } else {
        std::cout << "pos : (" << pos_x << "," << pos_y << "," << pos_z << "," << pos_w << ");";
        ASSERT_EQ(er, EMCPError::Error_None);
      }
    }

    {
      float cv_x = 0.0f, cv_y = 0.0f, cv_z = 0.0f;
      EMCPError er = _sensorModule->GetSensorModuleCompassValue(&cv_x, &cv_y, &cv_z, sensorModuleHandle);
      if ( er == EMCPError::Error_NoneMessage ) {
        std::cout << "cv : (" << "None" << ");";
      } else {
        std::cout << "cv : (" << cv_x << "," << cv_y << "," << cv_z << ");";
        ASSERT_EQ(er, EMCPError::Error_None);
      }
    }

    {
      float temperature = 0.0f;
      EMCPError er = _sensorModule->GetSensorModuleTemperature(&temperature, sensorModuleHandle);
      if ( er == EMCPError::Error_NoneMessage ) {
        std::cout << "Temp : (" << "None" << ");" << std::endl;
      } else {
        std::cout << "Temp : " << temperature << std::endl;
        ASSERT_EQ(er, EMCPError::Error_None);
      }
    }
  }

  void displayModules(const std::vector<MCPSensorModuleHandle_t> & vSensorModuleHandle,
    double fTimestamp,
    uint32_t _index) {
    ASSERT_NE(_sensorModule, nullptr);
    for ( auto sensorModuleHandle : vSensorModuleHandle ) {
      displayModule(sensorModuleHandle);
    }
  }

  void display(const MCPEvent_SensorModuleData_t & sensor_module_data_,
    double fTimestamp) {
    static int index = 0;
    displayModule(sensor_module_data_._sensorModuleHandle);
    std::cout << index++ << std::endl;
  }

  uint16_t _port;
  struct Tcp {
    std::string _ip;
    uint16_t _port;
  };
  std::unique_ptr<Tcp> _tcp;

  MCPApplicationHandle_t _applicationHandle;
  IMCPApplication * _application;
  IMCPSensorModule * _sensorModule;
};

TEST_F(pnlab_unittest, test) {
  configTCP("127.0.0.1", 7073);
  open();

  std::vector<MCPEvent_t> vEvents;
  for ( ;;) {
    pollNextEvent(vEvents);
    for ( const auto & event : vEvents ) {
      display(event);
    }
  }
  close();
}