# MixAM: A showcase of mixing ABC with mockturtle

This issue has been addressed for some time [here](https://github.com/lsils/mockturtle/issues/619). Currently, ABC has been built to a static library `libabc` and could be used to work with mockturtle.

> [!NOTE]
> Again, I( @wjrforcyber ) personally don't recommend you use it in real-world engineering, you should build what you need instead of merging everything together. This is probably just a lazy-man-workaround maybe for research purpose.

Showcase is in [experiments/aig_resubstitution_mix.cpp](experiments/aig_resubstitution_mix.cpp).

## Build
Try
```bash
mkdir build
cd build
cmake -DMOCKTURTLE_BUILD_EXPERIMENTS=ON ..
make aig_resubstitution_mix
./experiments/aig_resubstitution_mix
```
