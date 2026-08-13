#include "mcp_record_notify.h"

using namespace MocapApi;

CMCPRecordNotify::Manager::Manager() 
    : IMCPRecordNotify()
    , base::handle_manager<CMCPRecordNotify, MCPRecordNotifyHandle_t>()
{}

CMCPRecordNotify::Manager::~Manager() 
{}

CMCPRecordNotify::Manager* CMCPRecordNotify::Manager::get() 
{
    static Manager sManager;
    return &sManager;
}

EMCPError CMCPRecordNotify::Manager::DuplicateRecordNotify(MCPRecordNotifyHandle_t* duplicatedRecordNotifyHandle,
    MCPRecordNotifyHandle_t recordNotifyHandle) 
{
    if (nullptr != duplicatedRecordNotifyHandle) {
        return run(recordNotifyHandle, 
            [duplicatedRecordNotifyHandle, this](auto obj) {
                *duplicatedRecordNotifyHandle = insert(obj);
                _notifies[*duplicatedRecordNotifyHandle] = obj;
                return Error_None;
            });
    }
    else {
        return Error_InvalidParameter;
    }
}

EMCPError CMCPRecordNotify::Manager::RecordNotifyGetTakeName(const char** takeName,
    MCPRecordNotifyHandle_t recordNotifyHandle) 
{
    return run(recordNotifyHandle, [takeName](auto obj) {
            return obj->getTakeName(takeName);
        });
}

EMCPError CMCPRecordNotify::Manager::RecordNotifyGetTakePath(const char** takePath,
    MCPRecordNotifyHandle_t recordNotifyHandle) 
{
    return run(recordNotifyHandle, [takePath](auto obj) {
            return obj->getTakePath(takePath);
        });
}

EMCPError CMCPRecordNotify::Manager::RecordNotifyGetTakeSaveDir(const char** takeSaveDir,
    MCPRecordNotifyHandle_t recordNotifyHandle)
{
    return run(recordNotifyHandle, [takeSaveDir](auto obj) {
        return obj->getTakeSaveDir(takeSaveDir);
        });
}

EMCPError CMCPRecordNotify::Manager::RecordNotifyGetTakeFileSuffix(const char** takeFileSuffix,
    MCPRecordNotifyHandle_t recordNotifyHandle)
{
    return run(recordNotifyHandle, [takeFileSuffix](auto obj) {
        return obj->getTakeFileSuffix(takeFileSuffix);
        });
}

EMCPError CMCPRecordNotify::Manager::DestroyRecordNotify(MCPRecordNotifyHandle_t recordNotifyHandle)
{
    auto iter = _notifies.find(recordNotifyHandle);
    if (iter != _notifies.end()) {
        _notifies.erase(iter);
        return Error_None;
    }
    else {
        return Error_InvalidHandle;
    }
}

CMCPRecordNotify::CMCPRecordNotify(EMCPNotify type_,
    std::unique_ptr<MocapApi::JSON_MESSAGE> message) 
    : NotifyBase(type_, std::move(message))
    , _takeName()
    , _takePath()
    , _takeSaveDir()
    , _takeFileSuffix()
{}

CMCPRecordNotify::~CMCPRecordNotify() 
{}

EMCPError CMCPRecordNotify::initTakeName() 
{
    auto iter = message()._json->find("TakeName");
    if (iter != message()._json->end()) {
        _takeName = std::make_unique<std::string>(iter.value().get<std::string>());
        return Error_None;
    }
    else {
        return Error_NoneMessage;
    }
}

EMCPError CMCPRecordNotify::initTakeSaveDir() 
{
    auto iter = message()._json->find("TakeDir");
    if (iter != message()._json->end()) {
        _takeSaveDir = std::make_unique<std::string>(iter.value().get<std::string>());
        return Error_None;
    }
    else {
        return Error_NoneMessage;
    }
}

EMCPError CMCPRecordNotify::initTakeFileSuffix() 
{
    auto iter = message()._json->find("Suffix");
    if (iter != message()._json->end()) {
        _takeFileSuffix = std::make_unique<std::string>(iter.value().get<std::string>());
        return Error_None;
    }
    else {
        return Error_NoneMessage;
    }
}

EMCPError CMCPRecordNotify::getTakeName(const char** takeName) 
{
    EMCPError r = Error_None;
    if (nullptr != takeName) {
        if (nullptr != _takeName) {
            *takeName = _takeName->c_str();
        }
        else {
            r = initTakeName();
            if (r == Error_None) {
                *takeName = _takeName->c_str();
            }
        }
    }
    else {
        r = Error_InvalidParameter;
    }
    return r;
}

EMCPError CMCPRecordNotify::initTakePath() 
{
    EMCPError r = Error_None;
    if (nullptr == _takeName) {
        r = initTakeName();
    }
    if (r == Error_None && nullptr == _takeSaveDir) {
        r = initTakeSaveDir();
    }
    if (r == Error_None && nullptr == _takeFileSuffix) {
        r = initTakeFileSuffix();
    }
    if (r == Error_None) {
#ifdef WIN32
            const static char kSeparator = '\\';
#else
            const static char kSeparator = '/';
#endif
        _takePath = std::make_unique<std::string>();
        _takePath->reserve(_takeSaveDir->size() + _takeName->size() + _takeFileSuffix->size() + 1 + 1);
        _takePath->append(*_takeSaveDir);
        _takePath->push_back(kSeparator);
        _takePath->append(*_takeName);
        _takePath->push_back('.');
        _takePath->append(*_takeFileSuffix);
    }
    return r;
}

EMCPError CMCPRecordNotify::getTakePath(const char** takePath) 
{
    EMCPError r = Error_None;
    if (nullptr != takePath) {
        if (nullptr != _takePath) {
            *takePath = _takePath->c_str();
        }
        else {
            r = initTakePath();
            if (r == Error_None) {
                *takePath = _takePath->c_str();
            }
        }
    }
    else {
        r = Error_InvalidParameter;
    }
    return r;
}

EMCPError CMCPRecordNotify::getTakeSaveDir(const char** takeSaveDir) 
{
    EMCPError r = Error_None;
    if (nullptr != takeSaveDir) {
        if (nullptr != _takeSaveDir) {
            *takeSaveDir = _takeSaveDir->c_str();
        }
        else {
            r = initTakeSaveDir();
            if (r == Error_None) {
                *takeSaveDir = _takeSaveDir->c_str();
            }
        }
    }
    else {
        r = Error_InvalidParameter;
    }
    return r;
}

EMCPError CMCPRecordNotify::getTakeFileSuffix(const char** takeFileSuffix) 
{
    EMCPError r = Error_None;
    if (nullptr != takeFileSuffix) {
        if (nullptr != _takeFileSuffix) {
            *takeFileSuffix = _takeFileSuffix->c_str();
        }
        else {
            r = initTakeFileSuffix();
            if (r == Error_None) {
                *takeFileSuffix = _takeFileSuffix->c_str();
            }
        }
    }
    else {
        r = Error_InvalidParameter;
    }
    return r;
}
