#include "vke_base.hpp"

std::mutex vke_global_lock::global_mutex = { };

vke_global_lock::vke_global_lock()
{
  global_mutex.lock();
}

vke_global_lock::~vke_global_lock()
{
  global_mutex.unlock();
}
