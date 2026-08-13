#pragma once
#include <unordered_set>
#include <memory>
#include <algorithm>
#include <cassert>

namespace MocapApi {
    namespace base {
        template<typename Object, typename Handle>
        class handle_set 
            : public std::unordered_set<std::weak_ptr<Object>*>
        {

        public:
            using owp = std::weak_ptr<Object>;

            using osp = std::shared_ptr<Object>;

        private:
            using owpp = std::weak_ptr<Object>*;

            using super = std::unordered_set<owpp>;

        public:

            ~handle_set() 
            {
                std::for_each(super::begin(), super::end(),
                    [] (owpp pp_){
                    delete pp_;
                });
            }

            Handle insert(const owp & p)
            {
                return reinterpret_cast<Handle>(insert_internal(p));
            }

            Handle operator[](const owp & p) 
            {   return find_not_insert(p);  }

            Handle operator[](const osp & p) 
            {   return find_not_insert(p);  }

            typename super::const_iterator find(const osp & p) const 
            {   return find_const_internal(p);  }

            typename super::const_iterator find(const owp & p) const 
            {   return find_const_internal(p);  }

            bool has(Handle h) const 
            {   return super::find(reinterpret_cast<owpp>(h)) != super::end(); }

            osp lock(Handle h) const
            {
                assert(has(h));

                return reinterpret_cast<owpp>(h)->lock();
            }

        private:
            template<typename Op>
            owpp insert_internal(const Op & p)
            {
                auto pp = new owp(p);
                super::insert(pp);
                return pp;
            }

            template<typename Op>
            Handle find_not_insert(const Op & p)
            {
                auto iter = find_const_internal(p);
                owp * pp = nullptr;
                if (iter == super::end()) {
                    pp = insert_internal(p);
                }
                else {
                    pp = *iter;
                }
                return reinterpret_cast<Handle>(pp);
            }

            
            typename super::const_iterator find_const_internal(const osp & p)  const
            {
                auto iter = std::find_if(super::begin(), super::end(),
                    [&](owpp pp_) {
                        return pp_->lock() == p;
                });
                return iter;
            }
        };
    }
}