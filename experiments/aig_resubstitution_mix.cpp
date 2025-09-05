/* mockturtle: C++ logic network library
 * Copyright (C) 2018-2022  EPFL
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 */
#include <assert.h>
#include <iostream>
#include <mockturtle/io/write_aiger.hpp>
#include <string>
#include <vector>

#include <fmt/format.h>
#include <lorina/aiger.hpp>
#include <mockturtle/algorithms/aig_resub.hpp>
#include <mockturtle/algorithms/cleanup.hpp>
#include <mockturtle/algorithms/resubstitution.hpp>
#include <mockturtle/io/aiger_reader.hpp>
#include <mockturtle/networks/aig.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>
#include <experiments.hpp>

// This case is from the demo.c file from ABC repo
#if defined(ABC_NAMESPACE)
namespace ABC_NAMESPACE
{
    void   Abc_Start();
    void   Abc_Stop();
    // procedures to get the ABC framework and execute commands in it
    typedef struct Abc_Frame_t_ Abc_Frame_t;

    Abc_Frame_t * Abc_FrameGetGlobalFrame();
    int    Cmd_CommandExecute( Abc_Frame_t * pAbc, const char * sCommand );
}
#endif

int main()
{
  using namespace experiments;
  using namespace mockturtle;
  using namespace ABC_NAMESPACE;

  experiment<std::string, uint32_t, uint32_t, float, bool> exp( "aig_resubstitution", "benchmark", "size_before", "size_after", "runtime", "equivalent" );

  for ( auto const& benchmark : epfl_benchmarks() )
  {
    fmt::print( "[i] processing {}\n", benchmark );
    aig_network aig;
    if ( lorina::read_aiger( benchmark_path( benchmark ), aiger_reader( aig ) ) != lorina::return_code::success )
    {
      continue;
    }

    resubstitution_params ps;
    resubstitution_stats st;

    ps.max_pis = 8u;
    ps.max_inserts = 2u;
    ps.progress = false;

    const uint32_t size_before = aig.num_gates();
    depth_view depth_aig{ aig };
    fanout_view fanout_aig{ depth_aig };
    aig_resubstitution2( fanout_aig, ps, &st );

    aig = cleanup_dangling( aig );
    
    std::string b_path = fmt::format( "{}/{}/{}.aig", EXPERIMENTS_PATH, "tempABC_write", benchmark);
    write_aiger( aig, b_path );
    
    Abc_Frame_t * pAbc;
    Abc_Start();
    pAbc = Abc_FrameGetGlobalFrame();
    std::string s_resub = fmt::format("read {}; resub; write_aiger {}/{}/tempDump.aig;", b_path, EXPERIMENTS_PATH, "tempABC_write");
    if ( Cmd_CommandExecute( pAbc, s_resub.c_str() ) )
    {
        std::cerr << fmt::format("Cannot execute command \"{}\".\n", s_resub.c_str() ) << std::endl;
        return 1;
    }
    Abc_Stop();
    aig_network aigTemp;
    if ( lorina::read_aiger( fmt::format("{}/{}/tempDump.aig", EXPERIMENTS_PATH, "tempABC_write"), aiger_reader( aigTemp ) ) != lorina::return_code::success )
    {
      continue;
    }

    const auto cec = benchmark == "hyp" ? true : abc_cec( aigTemp, benchmark );

    exp( benchmark, size_before, aig.num_gates(), to_seconds( st.time_total ), cec );
  }

  exp.save();
  exp.compare();

  return 0;
}