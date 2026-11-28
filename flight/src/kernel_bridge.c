#include "kernel_bridge.h"
#include "rate_kernel.h"
void run_rate_kernel(const float ref[4],const float gyro[3],float dt,const float integral[2],const float filter[2],float demand[4],float next_i[2],float next_f[2]){
    rate_kernel(ref,gyro,dt,integral,filter,demand,next_i,next_f);
}
