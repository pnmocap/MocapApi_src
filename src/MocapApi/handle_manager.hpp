#pragma once

#include "handle_set.hpp"
#include <shared_mutex>
#include <mutex>

namespace MocapApi {
namespace base {
template<typename Object, typename Handle>
class handle_manager {
public:
  handle_manager()
    : _handles() { }

  ~handle_manager() { }

  template<typename Ptr>
  Handle insert(const Ptr & p) {
    std::unique_lock<std::shared_mutex>  lock(_mutex);
    return _handles.insert(p);
  }

  template<typename Fn>
  EMCPError run(Handle handle, const Fn & fn) {
    std::shared_lock<std::shared_mutex> lock(_mutex);
    if ( _handles.has(handle) ) {
      auto obj = _handles.lock(handle);
      lock.unlock();
      if ( obj ) {
        return fn(obj);
      } else {
        return Error_InvalidObject;
      }
    } else {
      return Error_InvalidHandle;
    }
  }

  std::shared_ptr<Object> lock(Handle handle,
    EMCPError * error) {
    std::shared_ptr<Object> obj;
    std::shared_lock<std::shared_mutex> lock(_mutex);
    if ( _handles.has(handle) ) {
      obj = _handles.lock(handle);
      lock.unlock();
    } else {
      lock.unlock();
      *error = Error_InvalidHandle;
    }
    return obj;
  }

  template<typename Ptr>
  Handle operator[](const Ptr & p) const {
    auto iter = _handles.find(p);
    if ( iter != _handles.end() ) {
      return  reinterpret_cast<Handle>(*iter);
    } else {
      return reinterpret_cast<Handle>(nullptr);
    }
  }

  template<typename Ptr>
  Handle operator[](const Ptr & p) {
    std::shared_lock<std::shared_mutex> lock(_mutex);
    return _handles[p];
  }

  Handle handle(std::shared_ptr<Object> obj) {
    if (0 != obj->_handle) {
      return obj->_handle;
    } else {
      return obj->_handle = insert(obj);
    }
  }

private:
  using handle_set = handle_set<Object, Handle>;
  std::shared_mutex _mutex;
  handle_set _handles;
};
}
}