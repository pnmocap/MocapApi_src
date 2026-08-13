#pragma once
namespace MocapApi {
class TestBase
  : public TestWithMemoryCheck {
  using Super = TestWithMemoryCheck;
public:
  TestBase()
    : Super()
    , _applicationInterface() { }
  // Sets up the test fixture.
  void SetUp() override {
    Super::SetUp();
    EMCPError err = MCPGetGenericInterface(IMCPApplication_Version,
      reinterpret_cast<void **>(&_applicationInterface));
    ASSERT_EQ(err, Error_None);
    ASSERT_NE(_applicationInterface, nullptr);
    initApplication();
  }

  // Tears down the test fixture.
  void TearDown() override {
    uninitApplication();
    Super::TearDown();
  }

  void pollEvents(std::vector<MCPEvent_t> * pvEvents) {
    uint32_t sizeOfEvents = 0;
    EMCPError err;
    do {
      sizeOfEvents = 0;
      err = _applicationInterface->PollApplicationNextEvent(
        nullptr, &sizeOfEvents, _application);
      ASSERT_EQ(err, Error_None);
      pvEvents->clear();
      pvEvents->resize(sizeOfEvents);
      std::for_each(pvEvents->begin(), pvEvents->end(),
        [] (MCPEvent_t & ev) {
        ev.size = sizeof(MCPEvent_t);
      });
      err = _applicationInterface->PollApplicationNextEvent(
        pvEvents->data(), &sizeOfEvents, _application);
    } while ( err == Error_MoreEvent );
    ASSERT_EQ(err, Error_None);
    pvEvents->resize(sizeOfEvents);
  }

  IMCPApplication * _applicationInterface;
  MCPApplicationHandle_t _application;

  class Settings {
  public:
    Settings()
      : _settingsInterface(nullptr)
      , _settings(0) {
      create();
    }

    ~Settings() {
      destroy();
    }

    static std::shared_ptr<Settings> load() {
      auto r = std::make_shared<Settings>();
      r->initUdp();
      return r;
    }

    operator MCPSettingsHandle_t() const {
      return _settings;
    }

  private:
    IMCPSettings * _settingsInterface;
    MCPSettingsHandle_t _settings;

    void create() {
      EMCPError err = MCPGetGenericInterface(IMCPSettings_Version,
        reinterpret_cast<void **>(&_settingsInterface));
      ASSERT_EQ(err, Error_None);
      ASSERT_NE(_settingsInterface, nullptr);
      _settingsInterface->CreateSettings(&_settings);
    }

    void initUdp() {
      _settingsInterface->SetSettingsUDP(7002, _settings);
      _settingsInterface->SetSettingsUDPServer("127.0.0.1",
        7001, _settings);
    }

    void destroy() {
      _settingsInterface->DestroySettings(_settings);
    }
  };

  void initApplication() {
    EMCPError err = _applicationInterface->CreateApplication(&_application);
    ASSERT_EQ(err, Error_None);
    ASSERT_NE(_application, 0);

    auto  settings = Settings::load();
    _applicationInterface->SetApplicationSettings(
      *settings, _application);

    err = _applicationInterface->OpenApplication(_application);
    ASSERT_EQ(err, Error_None);
  }

  void uninitApplication() {
    EMCPError err = _applicationInterface->CloseApplication(_application);
    ASSERT_EQ(err, Error_None);
    err = _applicationInterface->DestroyApplication(_application);
    ASSERT_EQ(err, Error_None);
  }


};
}

#ifdef GTEST_TEST
#undef GTEST_TEST
#endif
#define GTEST_TEST(test_suite_name, test_name)             \
  GTEST_TEST_(test_suite_name, test_name, MocapApi::TestBase, \
              ::testing::internal::GetTestTypeId())