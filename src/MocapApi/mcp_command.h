#pragma once

#include "MocapApi.h"
#include "handle_manager.hpp"
#include <list>
#include "libdu.h"

namespace MocapApi {

    using namespace libdu;
    class BaseCommand;

    class CMCPCommand
    {
    public:

        CMCPCommand();

        ~CMCPCommand();

        class Manager
            : public IMCPCommand
            , public base::handle_manager<CMCPCommand, MCPCommandHandle_t>
        {
        public:

            static Manager* get();

            EMCPError CreateCommand(uint32_t cmd, MCPCommandHandle_t* handle_) override final;

            EMCPError SetCommandExtraFlags(uint32_t extraFlags, MCPCommandHandle_t handle_) override final;

            EMCPError SetCommandExtraLong(uint32_t extraLongIndex, intptr_t extraLong,
                MCPCommandHandle_t handle_) override final;

            EMCPError GetCommandResultMessage(const char** pMsg, MCPCommandHandle_t handle_) override final;

            EMCPError GetCommandResultCode(uint32_t* pResCode, MCPCommandHandle_t handle_) override final;

            EMCPError GetCommandProgress(uint32_t progress, intptr_t extra, MCPCommandHandle_t handle_) override final;

            EMCPError DestroyCommand(MCPCommandHandle_t handle_) override final;

            EMCPError DuplicateCommand(MCPCommandHandle_t* duplicateCmd,
                MCPCommandHandle_t handle_) override final;

            EMCPError AddCommandExtraLong(uint32_t extraLongIndex, intptr_t extraLong,
                MCPCommandHandle_t handle_) override final;

            EMCPError GetCommandExtraLong(uint32_t extraLongIndex, intptr_t* pExtraLong,
                MCPCommandHandle_t handle_) override final;

            EMCPError RemoveCommandExtraLong(uint32_t extraLongIndex,
                MCPCommandHandle_t handle_) override final;

            EMCPError GetCommandTag(uint32_t* pTag, 
                MCPCommandHandle_t handle_) override final;

        private:

            std::list<std::shared_ptr<CMCPCommand>> _listCommand;

            Manager();

            ~Manager();

            Manager(const Manager& other) = delete;

            Manager& operator= (const Manager& other) = delete;

            Manager(Manager&& other) = delete;

            Manager& operator= (Manager&& other) = delete;
        };

        EMCPError init(uint32_t cmd);

        bool isComplete() const;

        void setExtraFlags(uint32_t extraFlags);

        void setExtraLong(uint32_t extraLongIndex, intptr_t extraLong);

        EMCPError getResultMessage(const char** pMsg);

        EMCPError getResultCode(uint32_t* pResCode);

        EMCPError getProgress(uint32_t progress, intptr_t extra);

        BaseCommand& internal();

        std::unique_ptr<BaseCommand> _command;

        CMCPCommand(const CMCPCommand& other) = delete;

        CMCPCommand& operator= (const CMCPCommand& other) = delete;

        CMCPCommand(CMCPCommand&& other) = delete;

        CMCPCommand& operator= (CMCPCommand&& other) = delete;
    };
}