#include "status_led.hpp"
#include <cassert>
#include <cstdint>
#include <initializer_list>
using namespace queuecaller;
int main() {
  for (uint32_t t=0;t<1000;t++) assert(statusLedOn(Status::Ready,t));
  unsigned connecting_on=0,error_on=0,error_rises=0;
  for (uint32_t t=0;t<1000;t++) {
    connecting_on+=statusLedOn(Status::Connecting,t);
    error_on+=statusLedOn(Status::Error,t);
    if (statusLedOn(Status::Error,t) && (t==0 || !statusLedOn(Status::Error,t-1))) error_rises++;
    for (Status s:{Status::Connecting,Status::Ready,Status::Error})
      assert(statusLedLevel(s,t,true)==!statusLedLevel(s,t,false));
  }
  assert(connecting_on==250 && error_on==500 && error_rises==4);
  assert(statusLedLevel(Status::Ready,0,true)==0);
  const uint32_t since=UINT32_MAX-200u, now=100u;
  assert(uint32_t(now-since)==301u);
  assert(!statusLedOn(Status::Connecting,uint32_t(now-since)));
}
