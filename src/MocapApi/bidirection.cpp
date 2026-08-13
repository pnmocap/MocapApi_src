#include "bidirection.h"
#include <cassert>
#include <mutex>
#include <list>
#include "mcp_command.h"
#include "socket.h"
#include "json_message.hpp"
#include "command.h"
#include "debug.h"

namespace MocapApi {
    namespace bidirection {

        const uint32_t Message::kFrameSize = sizeof(Message) 
            + sizeof(uint16_t) /* message block end tag */;

        Message::Message()
            : _beginTag(kBeginTag)
            , _subTag(0)
            , _contentsSize(0)
        {}

        Message::~Message()
        {}

        void Message::setContents(const std::string& bytes)
        {
            _contentsSize = bytes.size();
            ::memcpy(_contents, bytes.data(), _contentsSize);
        }

        void Message::assemble(uint16_t	subTag)
        {
            assert(_contentsSize > 0);
            _subTag = subTag;
            *reinterpret_cast<uint16_t*>(_contents + _contentsSize) = kEndTag;
        }

        bool Message::checkTail(void) const 
        {
            return *reinterpret_cast<const uint16_t*>(_contents + _contentsSize) == kEndTag;
        }

        class MessagePort::Impl
        {
        public:

            explicit Impl(std::shared_ptr<Socket> socket_)
                : _socket(socket_)
                , _mutexQueuedCommandList()
                , _listQueuedCommands()
                , _mutexResultCommandList()
                , _listReplyCommandList()
                , _mutexPostedErrorList()
                , _listPostedError()
            {}

            ~Impl()
            {
                _socket.reset();
            }

            uint32_t countEvents()
            {
                std::lock_guard<std::mutex> lockResultCommandList(_mutexResultCommandList);
                std::lock_guard<std::mutex> lock(_mutexPostedErrorList);
                return _listReplyCommandList.size() + _listPostedError.size();
            }

            EMCPError getErrorEvents(EVENT_CONTEXT& event_context)
            {
                if (event_context._reserved > event_context._size) {

                    EMCPError err = Error_None;
                    decltype(_listPostedError) listPostedError;
                    std::unique_lock<std::mutex> lockPostedErrorList(_mutexPostedErrorList);
                    auto count = event_context._reserved - event_context._size;;
                    if (_listPostedError.size() > count) {
                        moveListElement(_listPostedError,
                            listPostedError, count);
                        err = Error_MoreEvent;
                    }
                    else {
                        listPostedError.swap(_listPostedError);
                    }
                    lockPostedErrorList.unlock();
                    pollErrorEvents(event_context, listPostedError);
                    return err;

                }
                else {
                    std::unique_lock<std::mutex> lockPostedErrorList(_mutexPostedErrorList);
                    return _listPostedError.empty() ? Error_None : Error_MoreEvent;
                }
            }

            EMCPError getResponseEvents(EVENT_CONTEXT& event_context)
            {
                if (event_context._reserved > event_context._size) {
                    EMCPError err = Error_None;
                    decltype(_listReplyCommandList) resultCommandList;
                    std::unique_lock<std::mutex> lockResultCommandList(_mutexResultCommandList);
                    auto count = event_context._reserved - event_context._size;;
                    if (_listReplyCommandList.size() > count) {
                        moveListElement(_listReplyCommandList,
                            resultCommandList, count);
                        err = Error_MoreEvent;
                    }
                    else {
                        resultCommandList.swap(_listReplyCommandList);
                    }
                    lockResultCommandList.unlock();
                    pollResponseEvents(event_context, resultCommandList);
                    return err;
                }
                else {
                    std::unique_lock<std::mutex> lockResultCommandList(_mutexResultCommandList);
                    return _listReplyCommandList.empty() ? Error_None : Error_MoreEvent;
                }
            }

            template<typename iterator>
            bool handleMessage(iterator& iter, const nlohmann::json& json_)
            {
                bool handled = false;
                auto cmd = iter->lock();
                if (cmd) {
                    if (cmd->internal().canHandle(json_)) {
                        std::lock_guard<std::mutex> lockResultCommandList(_mutexResultCommandList);
                        EMCPReplay replay;
                        cmd->internal().handleJson(json_, &replay);
                        auto iter = std::find_if(_listReplyCommandList.begin(),
                            _listReplyCommandList.end(),
                            [&cmd](const auto& replay) {
                                return replay._command.lock() == cmd;
                            });
                        if (iter != _listReplyCommandList.end()) {
                            iter->update(replay);
                        }
                        else {
                            _listReplyCommandList.emplace_back(cmd, replay);
                        }
                        handled = true;
                    }
                    else {
                        ++iter;
                    }
                }
                else {
                    auto eiter = iter;
                    ++iter;
                    _listQueuedCommands.erase(eiter);
                }
                return handled;
            }

            void handleMessage(JSON_MESSAGE& msg)
            {
                bool handled = false;
                std::unique_lock<std::mutex> lockQueuedCommandList(_mutexQueuedCommandList);
                auto iter = _listQueuedCommands.begin();
                while ((iter != _listQueuedCommands.end())
                    && (!handled)) {
                    handled = handleMessage(iter, *msg._json);
                }
                if (!handled) {
                    debug::log::get()->error("The message has not been processed.");
                }
            }

            void queuedCommand(std::shared_ptr<CMCPCommand> cmd)
            {
                std::unique_lock<std::mutex> lockQueuedCommandList(_mutexQueuedCommandList);
                _listQueuedCommands.push_back(cmd);
                lockQueuedCommandList.unlock();
                std::weak_ptr<CMCPCommand> wkCmd(cmd);

                MutableBuffer buff;
                auto json_ = cmd->internal().json().dump();
                buff.resize(bidirection::Message::kFrameSize + json_.size());
                auto msg = new (buff.data())bidirection::Message;
                msg->setContents(json_);
                msg->assemble(bidirection::kJsonTag);

                _socket->postMessage(buff,
                    [this, wkCmd](EMCPError error_) {
                        if (error_ != Error_None) {
                            std::lock_guard<std::mutex> lockPostedErrorList(_mutexPostedErrorList);
                            _listPostedError.emplace_back(error_, wkCmd);
                        }

                    });
            }

        private:

            std::shared_ptr<Socket> _socket;

            std::mutex _mutexQueuedCommandList;
            std::list<std::weak_ptr<CMCPCommand>> _listQueuedCommands;

            std::mutex _mutexResultCommandList;
            struct REPLY
            {
                REPLY(std::weak_ptr<CMCPCommand> command,
                    EMCPReplay replay)
                    : _command(command)
                    , _replay(replay)
                    , _fTimestamp(std::clock() / double(CLOCKS_PER_SEC))
                {}

                void update(EMCPReplay replay)
                {
                    _replay = replay;
                    _fTimestamp = std::clock() / double(CLOCKS_PER_SEC);
                }

                std::weak_ptr<CMCPCommand> _command;
                double _fTimestamp;
                EMCPReplay _replay;
            };
            std::list<REPLY> _listReplyCommandList;

            struct POSTED_ERROR
            {
                POSTED_ERROR(EMCPError error_,
                    std::weak_ptr<CMCPCommand> command_)
                    : _error(error_)
                    , _command(command_)
                    , _fTimestamp(std::clock() / double(CLOCKS_PER_SEC))
                {}
                EMCPError _error;
                std::weak_ptr<CMCPCommand> _command;
                double _fTimestamp;
            };
            std::mutex _mutexPostedErrorList;
            std::list<POSTED_ERROR> _listPostedError;

            void pollResponseEvents(EVENT_CONTEXT& event_context,
                const std::list<REPLY>& resultCommandList)
            {
                auto iter = resultCommandList.begin();
                while ((event_context._reserved > event_context._size)
                    && (iter != resultCommandList.end())) {
                    auto cmd = iter->_command.lock();
                    if (nullptr != cmd) {
                        fillResponseEvent(event_context.pEvent[event_context._size++],
                            cmd, *iter);
                    }
                    ++iter;
                }
            }

            void pollErrorEvents(EVENT_CONTEXT& event_context,
                const std::list<POSTED_ERROR>& postedErrorList)
            {
                auto iter = postedErrorList.begin();
                while ((event_context._reserved > event_context._size)
                    && (iter != postedErrorList.end())) {
                    auto cmd = iter->_command.lock();
                    if (nullptr != cmd) {
                        fillErrorEvent(event_context.pEvent[event_context._size++],
                            cmd, *iter);
                    }
                }
            }

            template<class Type>
            void moveListElement(std::list<Type>& source,
                std::list<Type>& target, std::size_t count)
            {
                auto iter = source.begin();
                while ((iter != source.end())
                    && (count > 0)) {
                    target.push_back(*iter);
                    auto era_iter = iter++;
                    source.erase(era_iter);
                    --count;
                }
            }

            void fillErrorEvent(MCPEvent_t& event_,
                std::shared_ptr<CMCPCommand> cmd,
                const POSTED_ERROR& postedError)
            {
                event_.eventType = MCPEvent_Error;
                event_.fTimestamp = postedError._fTimestamp;
                event_.eventData.systemError.error = postedError._error;
                event_.eventData.systemError.info0 = (*CMCPCommand::Manager::get())[cmd];
            }

            void fillResponseEvent(MCPEvent_t& event_, std::shared_ptr<CMCPCommand> cmd, const REPLY& reply)
            {
                event_.fTimestamp = reply._fTimestamp;
                event_.eventType = MCPEvent_CommandReply;
                event_.eventData.commandRespond._commandHandle = (*CMCPCommand::Manager::get())[cmd];
                event_.eventData.commandRespond._replay = reply._replay;
            }
        };

        MessagePort::MessagePort(std::shared_ptr<Socket> socket_)
            : _impl(std::make_unique<Impl>(socket_))
        {}

        MessagePort::~MessagePort()
        {}

        MessagePort::Impl* MessagePort::impl() const
        {
            return _impl.get();
        }

        void MessagePort::operator()(JSON_MESSAGE& msg)
        {
            assert(nullptr != _impl);

            return _impl->handleMessage(msg);
        }

        void MessagePort::queuedCommand(std::shared_ptr<CMCPCommand> cmd)
        {
            assert(nullptr != _impl);

            _impl->queuedCommand(cmd);
        }

        uint32_t MessagePort::countEvents() const
        {
            assert(nullptr != _impl);

            return _impl->countEvents();
        }

        EMCPError MessagePort::getEvents(EVENT_CONTEXT& event_context)
        {
            assert(nullptr != _impl);

            auto err_ = _impl->getResponseEvents(event_context);
            if (err_ == Error_None) {
                err_ = _impl->getErrorEvents(event_context);
            }
            return err_;
        }
    }
}