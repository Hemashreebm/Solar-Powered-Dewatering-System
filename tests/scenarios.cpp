#include "pump_controller.h"
#include "check.h"
#include <fstream>
#include <limits>

int main() {
    PumpController pump;
    std::ofstream trace("examples/pump-trace.csv");
    trace << "case,now_ms,level_pct,battery_V,high_float,mock_relay,fault,mock_sms_count\n";
    int messages = 0;
    auto step = [&](const char* tag, uint32_t t, SensorReading s, Request req, bool on, Fault fault) {
        bool previous = pump.on;
        Fault old = pump.fault;
        pump.update(t,s,req);
        messages += previous != pump.on || old != pump.fault;
        trace << tag << ',' << t << ',' << s.level << ',' << s.volts << ',' << s.highFloat
              << ',' << pump.on << ',' << int(pump.fault) << ',' << messages << '\n';
        check(pump.on == on && pump.fault == fault,tag);
    };
    SensorReading s{85,3.8f,true,true,true,0};
    check(!pump.on,"reboot default off");
    step("high starts",0,s,Request::Auto,true,Fault::None);
    s.level=50; s.highFloat=false;
    step("hysteresis",100,s,Request::Auto,true,Fault::None);
    s.level=20;
    step("low stops",200,s,Request::Auto,false,Fault::None);
    s.highFloat=true;
    step("float contradicts level",300,s,Request::On,false,Fault::Conflict);
    s.level=85;
    step("manual lockout",310,s,Request::On,false,Fault::Conflict);
    step("ack leaves off",320,s,Request::Reset,false,Fault::None);
    step("restart",330,s,Request::Auto,true,Fault::None);
    s.sampled=300330;
    step("runtime cap",s.sampled,s,Request::Auto,false,Fault::Timeout);
    step("timeout latched",s.sampled+1,s,Request::On,false,Fault::Timeout);
    step("stale",s.sampled+1501,s,Request::Reset,false,Fault::Stale);
    s.volts=3.1f;
    step("brownout",s.sampled,s,Request::On,false,Fault::Battery);
    s.volts=3.8f; s.link=false;
    step("lost heartbeat",s.sampled,s,Request::Auto,false,Fault::Link);
    s.link=true; s.level=std::numeric_limits<float>::quiet_NaN();
    step("invalid echo",s.sampled,s,Request::On,false,Fault::Invalid);
    check(fabs(batteryVolts(1900)-3.8)<1e-5,"divider calibration example");
    check(messages>0,"mock alert sink exercised");
    check(trace.good(),"trace written");
}
