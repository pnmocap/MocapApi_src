#pragma once

#include <memory>
#include <vector>
#include <string>
#include <type_traits>
#include <functional>
#include <system_error>

namespace libdu {

    typedef char IP_V4_ADDRESS_STRING[16];

    typedef struct SERVER_CONNECT_PARAMS
    {
        uint16_t    messagePort;
        uint16_t    commandPort;
        uint32_t    connectionType;
        IP_V4_ADDRESS_STRING    serverAddress;
        IP_V4_ADDRESS_STRING    multicastAddress;
    } SERVER_CONNECT_PARAMS;

    typedef struct CLIENT_CONNECT_PARAMS
    {
        uint16_t    messagePort;
        uint16_t    commandPort;
        uint32_t    connectionType;
        IP_V4_ADDRESS_STRING    localAddress;
        IP_V4_ADDRESS_STRING    serverAddress;
        IP_V4_ADDRESS_STRING    multicastAddress;
    } CLIENT_CONNECT_PARAMS;

    class MutableBuffer;
    struct buffer_t;

    template<class _Ty>
    struct is_reinterpretable_class;

    class Buffer
    {
    public:
        explicit Buffer(const std::string& bytes);

        explicit Buffer(MutableBuffer buffer);

        Buffer();

        Buffer(const Buffer& other);

        Buffer& operator= (const Buffer& other);

        Buffer(Buffer&& other);

        Buffer& operator= (Buffer&& other);

        ~Buffer();

        class Piece
        {
        public:
            ~Piece();

            template<typename Type, typename = std::enable_if_t<std::is_fundamental_v<Type>>>
            operator Type& ()
            {
                return *reinterpret_cast<Type*>(data(sizeof(Type)));
            }

            template<typename Type, typename = std::enable_if_t<std::is_fundamental_v<Type>>>
            operator Type () const
            {
                return *reinterpret_cast<const Type*>(data(sizeof(Type)));
            }

            template<typename Type, typename = std::enable_if_t<is_reinterpretable_class<Type>::value>>
            operator const Type& () const 
            {
                return *reinterpret_cast<const Type*>(data(sizeof(Type)));
            }

            operator Buffer ()const;

            template<typename Type>
            bool operator==(const Type& other) const
            {
                return (*reinterpret_cast<const Type*>(data(sizeof(Type)))) == other;
            }

            template<typename Type>
            Type operator&(const Type& other) const
            {
                return (*reinterpret_cast<const Type*>(data(sizeof(Type)))) & other;
            }

            template<typename Type>
            Type operator|(const Type& other) const
            {
                return (*reinterpret_cast<const Type*>(data(sizeof(Type)))) | other;
            }

            template<typename Type>
            Type operator|=(const Type& other)
            {
                return (*reinterpret_cast<Type*>(data(sizeof(Type)))) |= other;
            }

            void copy(const void* data_,
                std::size_t size_);

            void copyTo(void* buf, std::size_t size_) const;

            std::size_t size(void) const;

            class Impl;

            Impl* impl(void) const;

            Piece(std::unique_ptr<Impl> impl_);

        private:
            std::unique_ptr<Impl> _impl;

            void* data(std::size_t size_);

            const void* data(std::size_t size_) const;
        };

        std::size_t size(void) const;

        const void* data(std::size_t size_) const;

        const Piece operator[](std::size_t index) const;

        template<typename Type, typename = std::enable_if_t<std::is_fundamental_v<Type>>>
        operator const Type& ()
        {
            return *reinterpret_cast<const Type*>(data(sizeof(Type)));
        }

        template<typename Type, typename = std::enable_if_t<std::is_fundamental_v<Type>>>
        operator Type () const
        {
            return *reinterpret_cast<const Type*>(data(sizeof(Type)));
        }

        template<typename Type, typename = std::enable_if_t<is_reinterpretable_class<Type>::value>>
        operator const Type& () const
        {
            return *reinterpret_cast<const Type*>(data(sizeof(Type)));
        }

        operator Buffer ()const;

        template<typename Type>
        bool operator==(const Type& other) const
        {
            return (*reinterpret_cast<const Type*>(data(sizeof(Type)))) == other;
        }

        template<typename Type>
        Type operator&(const Type& other) const
        {
            return (*reinterpret_cast<const Type*>(data(sizeof(Type)))) & other;
        }

        template<typename Type>
        Type operator|(const Type& other) const
        {
            return (*reinterpret_cast<const Type*>(data(sizeof(Type)))) | other;
        }

        template<typename Type>
        Type operator|=(const Type& other)
        {
            return (*reinterpret_cast<Type*>(data(sizeof(Type)))) |= other;
        }

        void copyTo(void* buf, std::size_t size_) const;

        operator bool() const;

        bool operator !()const;

        template<typename Type, std::size_t Size>
        bool operator==(const Type(&v)[Size]) const
        {
            return equal(v, Size * sizeof(Type));
        }

        template<typename Type>
        bool operator==(const std::vector<Type>& v) const
        {
            return equal(v.data(), v.size() * sizeof(Type));
        }

        class Impl;

        Impl* impl(void) const;

        bool equal(const void* buf, std::size_t size) const;

        explicit Buffer(std::unique_ptr<Impl> impl_);

    protected:
        std::unique_ptr<Impl> _impl;
    };

    class MutableBuffer
        : public Buffer
    {
    public:
        MutableBuffer();

        explicit MutableBuffer(std::size_t size_);

        MutableBuffer(const MutableBuffer& other);

        MutableBuffer& operator= (const MutableBuffer& other);

        MutableBuffer(MutableBuffer&& other);

        MutableBuffer& operator= (MutableBuffer&& other);

        ~MutableBuffer();

        MutableBuffer& resize(std::size_t size_);

        MutableBuffer& append(const void* data_,
            std::size_t size_);

        MutableBuffer& copy(const void* data_,
            std::size_t size_);

        template<typename Type, typename = std::enable_if_t < std::is_fundamental<Type>::value>>
        MutableBuffer& append(const Type& type)
        {
            *reinterpret_cast <Type*>(appendBlock(sizeof(Type))) = type;
            return *this;
        }

        template<typename Type, std::size_t Size, typename = std::enable_if_t < std::is_fundamental<Type>::value>>
        MutableBuffer& append(const Type(&v)[Size])
        {
            append(v, Size * sizeof(Type));
            return *this;
        }

        MutableBuffer& append(const std::string& str)
        {
            append(str.data(), str.size());
            return *this;
        }

        MutableBuffer& append(const Buffer& buf);

        Piece operator[](std::size_t index);

        const Piece operator[](std::size_t index) const;

        MutableBuffer& reserve(std::size_t new_cap);

        std::size_t capacity() const;

        void* data() const;

        MutableBuffer& removeLeft(std::size_t size_);

    private:
        void* appendBlock(std::size_t size_);
    };

    class ClientRef
    {
    public:
        ClientRef();

        ~ClientRef();

        ClientRef(const ClientRef& other);

        ClientRef& operator= (const ClientRef& other);

        ClientRef(ClientRef&& other);

        ClientRef& operator= (ClientRef&& other);

        explicit operator bool() const;

        bool operator !() const;

        const std::string& info() const;

        const IP_V4_ADDRESS_STRING& address(void) const;

        uint16_t port() const;

        bool operator ==(const ClientRef& other) const;

        std::size_t tag(void) const;

        class Impl;

        Impl* impl() const;

        explicit ClientRef(std::shared_ptr<Impl> impl_);

    private:

        std::shared_ptr<Impl> _impl;
    };

    class Server
    {
    public:
        Server();

        ~Server();

        class AsyncObserver
        {
        public:

            AsyncObserver();

            ~AsyncObserver();

            using ClientConnectedCallback = std::function<void(ClientRef /*client*/)>;

            void setClientConnectedCallback(ClientConnectedCallback callback);

            const ClientConnectedCallback& clientConnectedCallback(void) const;

            using ClientDisconnectedCallback = std::function<void(ClientRef /*client*/)>;

            void setClientDisconnectedCallback(ClientDisconnectedCallback callback);

            const ClientDisconnectedCallback& clientDisconnectedCallback(void) const;

            using ClientLostCallback = std::function<void(ClientRef /*client*/)>;

            void setClientLostCallback(ClientLostCallback callback);

            const ClientDisconnectedCallback& clientLostCallback(void) const;

            using ErrorOccurredCallback = std::function<void(std::error_code /*error_*/)>;

            void setErrorOccurredCallback(ErrorOccurredCallback callback);

            const ErrorOccurredCallback& errorOccurredCallback(void) const;

            using MessageArrivedCallback = std::function<void(const Buffer& /*buf*/, ClientRef /*client*/)>;

            void setMessageArrivedCallback(MessageArrivedCallback callback);

            const MessageArrivedCallback& messageArrivedCallback(void) const;

            AsyncObserver(const AsyncObserver& other);

            AsyncObserver& operator= (const AsyncObserver& other);

            AsyncObserver(AsyncObserver&& other);

            AsyncObserver& operator= (AsyncObserver&& other);

            class Impl;

            Impl* impl() const;

        private:
            std::unique_ptr<Impl> _impl;
        };

        void setObserver(AsyncObserver observer_);

        const AsyncObserver& observer(void) const;

        void open(const SERVER_CONNECT_PARAMS& connect_params,
            AsyncObserver observer);

        void open(const SERVER_CONNECT_PARAMS& connect_params);

        void close();

        void send(Buffer buffer);

        void send(Buffer buffer, ClientRef client_);

        std::vector<ClientRef> clients();

        void setInfo(const char* info_, std::size_t size_);

        Server(const Server& other) = delete;

        Server& operator= (const Server& other) = delete;

        Server(Server&& other) = delete;

        Server& operator= (Server&& other) = delete;

        class Impl;

        Impl* impl() const;

    private:
        std::unique_ptr<Impl> _impl;
    };

    class Client
    {
    public:
        class AsyncObserver
        {
        public:

            AsyncObserver();

            ~AsyncObserver();

            using ConnectedServerCallback = std::function<void(const std::string& /*serverInfo*/)>;

            void setConnectedServerCallback(ConnectedServerCallback callback);

            const ConnectedServerCallback& connectedServerCallback(void) const;

            using ServerLostCallback = std::function<void(void)>;

            void setServerLostCallback(ServerLostCallback callback);

            const ServerLostCallback& serverLostCallback(void) const;

            using ServerDisconnectedCallback = std::function<void(void)>;

            void setServerDisconnectedCallback(ServerDisconnectedCallback callback);

            const ServerDisconnectedCallback& serverDisconnectedCallback(void) const;

            using ErrorOccurredCallback = std::function<void(std::error_code /*error*/)>;

            void setErrorOccurredCallback(ErrorOccurredCallback callback);

            const ErrorOccurredCallback& errorOccurredCallback(void) const;

            using MessageArriveCallback = std::function<void(const Buffer& /*buffer*/)>;

            void setMessageArriveCallback(MessageArriveCallback callback);

            const MessageArriveCallback& messageArriveCallback(void) const;

            AsyncObserver(const AsyncObserver& other);

            AsyncObserver& operator= (const AsyncObserver& other);

            AsyncObserver(AsyncObserver&& other);

            AsyncObserver& operator= (AsyncObserver&& other);

            class Impl;

            Impl* impl() const;

        private:
            std::unique_ptr<Impl> _impl;
        };

        Client();

        ~Client();

        void setObserver(AsyncObserver observer_);

        const AsyncObserver& observer(void) const;

        void open(const CLIENT_CONNECT_PARAMS& connect_params,
            AsyncObserver observer_);

        void open(const CLIENT_CONNECT_PARAMS& connect_params);

        void close();

        void setInfo(const char* info_, std::size_t size_);

        void send(Buffer buffer);

        Client(const Client& other) = delete;

        Client& operator= (const Client& other) = delete;

        Client(Client&& other) = delete;

        Client& operator= (Client&& other) = delete;

        class Impl;

        Impl* impl() const;

    private:
        std::unique_ptr<Impl> _impl;
    };
}
