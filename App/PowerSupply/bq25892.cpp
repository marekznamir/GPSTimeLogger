#include "bq25892.hpp"
#include "bq25892Utility.hpp"
#include "Interface/PowerSupplyPort.hpp"

namespace app::bq25892
{

namespace ps = port::powersupply;

void handleInterrupt()
{
    /*
    Power and charging event
    */

    Register<REG11> reg11;
    ps::readRegisters(bq25892I2cAddress, REG11::kAddress, &reg11.raw, sizeof(reg11));

}

}