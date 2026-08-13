#pragma once
#include "MocapApi.h"
#include "handle_manager.hpp"
#include <unordered_map>
#include "notify_handlers.h"

namespace MocapApi {
    class CMCPRecordNotify
        : public NotifyBase
    {
    public:

        CMCPRecordNotify(EMCPNotify type_, 
            std::unique_ptr<MocapApi::JSON_MESSAGE> message);

        ~CMCPRecordNotify();

        EMCPError getTakeName(const char** takeName);

        EMCPError getTakePath(const char** takePath);

        EMCPError getTakeSaveDir(const char** takeSaveDir);

        EMCPError getTakeFileSuffix(const char** takeFileSuffix);

        class Manager 
            : public IMCPRecordNotify
            , public base::handle_manager<CMCPRecordNotify, MCPRecordNotifyHandle_t>
        {
        public:
            static Manager* get();

            EMCPError DuplicateRecordNotify(MCPRecordNotifyHandle_t* duplicatedRecordNotifyHandle,
                MCPRecordNotifyHandle_t recordNotifyHandle) override final;

            EMCPError RecordNotifyGetTakeName(const char** takeName,
                MCPRecordNotifyHandle_t recordNotifyHandle) override final;

            EMCPError RecordNotifyGetTakePath(const char** takePath,
                MCPRecordNotifyHandle_t recordNotifyHandle) override final;

            EMCPError RecordNotifyGetTakeSaveDir(const char** takeSaveDir,
                MCPRecordNotifyHandle_t recordNotifyHandle) override final;

            EMCPError RecordNotifyGetTakeFileSuffix(const char** takeFileSuffix,
                MCPRecordNotifyHandle_t recordNotifyHandle) override final;

            EMCPError DestroyRecordNotify(MCPRecordNotifyHandle_t recordNotifyHandle) override final;

        private:
            Manager();

            ~Manager();

            std::unordered_map<MCPRecordNotifyHandle_t, std::shared_ptr<CMCPRecordNotify>> _notifies;
        };
        
        std::unique_ptr<std::string> _takeName;
        std::unique_ptr<std::string> _takePath;
        std::unique_ptr<std::string> _takeSaveDir;
        std::unique_ptr<std::string> _takeFileSuffix;


        EMCPError initTakeName();
        EMCPError initTakePath();
        EMCPError initTakeSaveDir();
        EMCPError initTakeFileSuffix();
    };
}