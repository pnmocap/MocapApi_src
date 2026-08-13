#pragma once
#include <memory>

namespace libdu {
    namespace base {

        template<class Class>
        class ref
        {
            class CtrlBlockBase {
            public:
                CtrlBlockBase(Class * obj) 
                    : _obj(obj)
                {}

                virtual ~CtrlBlockBase() = default;
                
                virtual void destroy() = 0;

                Class * get() const 
                {
                    return _obj;
                }

            protected:
                Class * _obj;
            };

            template<typename Dtr>
            class CtrlBlock
                : public CtrlBlockBase
            {
                using super = CtrlBlockBase;
            public:
                CtrlBlock(Class * obj, Dtr dtr) 
                    : CtrlBlockBase(obj)
                    , _dtr(dtr)
                {}

                void destroy() final
                {
                    _dtr(super::_obj);
                    super::_obj = nullptr;
                }

            private:
                Dtr _dtr;
            };
            template<typename Dtr>
            static std::shared_ptr<CtrlBlockBase> createCtrlBlock(Class * obj, Dtr dtr) 
            {
                return std::make_shared<CtrlBlock<Dtr>>(obj, dtr);
            }

        public:

            ref() 
                : _ctrlBlock()
            {}

            template<typename Dtr>
            ref(Class * obj, Dtr dtr) 
                : _ctrlBlock(createCtrlBlock(obj, dtr))
            {}

            ~ref() 
            {
                destroy();
            }

            explicit operator bool() const 
            {
                return _ctrlBlock != nullptr;;
            }

            Class & operator *() const 
            {
                if (_ctrlBlock) {
                    return *(_ctrlBlock->get());
                }
                else {
                    throw std::runtime_error("");
                }
            }

            Class * operator->() const 
            {
                if (_ctrlBlock) {
                    return _ctrlBlock->get();
                }
                else {
                    throw std::runtime_error("");
                }
            }

            Class * get() const 
            {
                if (_ctrlBlock) {
                    return _ctrlBlock->get();
                }
                else {
                    throw std::runtime_error("");
                }
            }

            Class * release(void) 
            {
                if (_ctrlBlock) {
                    //  [10/16/2020 brian.wang]
                    auto obj = _ctrlBlock->get();
                    _ctrlBlock = nullptr;
                    return obj;
                }
                else {
                    return nullptr;
                }
            }

            bool operator !=(std::nullptr_t) const 
            {
                if (_ctrlBlock) {
                    return _ctrlBlock->get() != nullptr;
                }
                else {
                    return true;
                }
            }

            ref(const ref & other) 
                : _ctrlBlock(other._ctrlBlock)
            {}

            ref& operator= (const ref & other) 
            {
                destroy();
                _ctrlBlock = other._ctrlBlock;
                return *_ctrlBlock;
            }

            ref(ref && other) 
                : _ctrlBlock(std::move(other._ctrlBlock))
            {}

            ref& operator= (ref && other) 
            {
                destroy();
                _ctrlBlock = std::move(other._ctrlBlock);
                return *this;
            }

        private:
            std::shared_ptr<CtrlBlockBase> _ctrlBlock;

            void destroy() 
            {
                if (nullptr != _ctrlBlock) {
                    if (_ctrlBlock.use_count() == 1) {
                        _ctrlBlock->destroy();
                    }
                    _ctrlBlock = nullptr;
                }
            }
        };

        template <class Class>
        bool operator != (std::nullptr_t, ref<Class> ptr)
        {
            return ptr != nullptr;
        }

    }
}