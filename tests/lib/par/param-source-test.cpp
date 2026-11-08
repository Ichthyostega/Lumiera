/*
  ParamSource(Test)  -  verify connection to a parameter data/automation source

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file param-source-test.cpp
 ** unit test \ref ParamSource_test
 */


#include "test/run.hpp"
//#include "test/test-helper.hpp"
#include "lib/par/param-source.hpp"
#include "lib/par/parameter.hpp"
#include "lib/time/timevalue.hpp"
#include "test/test-helper.hpp"
#include "test/diagnostic-output.hpp"////////////////////TODO

//#include <utility>
//#include <string>
//#include <vector>
#include <limits>

using test::showType;
//using std::string;
//using std::vector;
//using std::swap;


namespace lib {
namespace par {
namespace test{
  
//  using lumiera::error::LUMIERA_ERROR_LOGIC;
  using lib::time::Time;
  using lib::time::TimeVar;
  using lib::time::FSecs;
  
  namespace {//Test fixture....
    
    template<typename NUM>
    constexpr NUM _MAX = std::numeric_limits<NUM>::max();
    
    template<typename NUM>
    constexpr NUM _MIN = std::numeric_limits<NUM>::lowest();
    
    /**
     * Helper to simplify writing dummy automation functions.
     * In real usage, the automation function must use a proper time grid, which depends
     * on the Placement of the automation. Thus the Builder must be involved in some way.
     * This test circumvents this additional problem, by providing a "backdoor" to extract
     * just some numeric value from a Lumiera time.
     * @warning Please do not take this as an example of the proper use of Lumiera Time;
     *   quite the opposite of what this code suggests, Time values are in fact designed
     *   to be opaque and must be _quantised into a timecode format_ in order
     *   to obtain any sort of "value".
     */
    template<par_basetype T>
    inline T
    seconds (TimeVar tv)
    {
      return boost::rational_cast<T>(FSecs(tv));
    }
  }//(End)Test fixture
  
  
  
  
  
  
  
  
  
  /**************************************************************************//**
   * @test verify generation of (Automation)sources as attached to a consumer,
   *       which is itself a \ref Provision, either from a Parameter proper,
   *       or by itself a ParamSource:
   */
  class ParamSource_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          simpleUsage();
          verify_Builder();
          verify_Connection();
          verify_TypeHandling();
          verify_ScaleConversion();
          verify_Provision_interface();
        }
      
      
      /** @test synopsis: how to attach a function as overlay to a Parameter */
      void
      simpleUsage()
        {
          auto fun = [&](Time t){ return -seconds<int>(t) / 2; };
          CHECK (-2 == fun(Time{FSecs(4)}));
          
          Parameter param = Parameter::forValue(1).build();
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(4)}));
          
          auto src = wrapSource (fun);
          param.connect(src);
          CHECK (-1 == param.pullAt<int> (Time{FSecs(4)}));
          CHECK (-2 == param.pullAt<int> (Time{FSecs(6)}));
          CHECK ( 1 == param.getVal<int>());
          
          param.disconnect();
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(4)}));
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(6)}));
          CHECK ( 1 == param.getVal<int>());
        }
      
      
      /** @test demonstrate variants how to build a ParamSource
       * @todo WIP 10/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_Builder()
        {
          // Helper to evaluate a ParamSource (given as Provision&) at some time
          // and join the result with a base val, which must be of compatible type.
          auto testEval = []<par_basetype T>
                          (Provision const& src, Time t, T baseval) -> T
                            {
                              T result(0);
                              src.joinAt (t, asValBuff(baseval), asValBuff(result));
                              return result;
                            };
          auto time = [](int seconds){ return Time{FSecs(seconds)}; };
          
          
           //------Case-1 : use a function as Automation / ParamSrc
          //
          auto fun = [&](Time t){ return seconds<int>(t); };
          auto src = wrapSource (fun);
          CHECK (6 == testEval (src, time( 2), 4));
          CHECK (1 == testEval (src, time(-1), 2));
          CHECK (2 == testEval (src, time( 0), 2));
        }
      
      
      /** @test verify connecting sources and parameters,
       *        and how to chain and combine several ParamSoruce
       * @todo WIP 10/26 🔁 define ⟶ implement
       */
      void
      verify_Connection()
        {
        }
      
      
      /** @test verify proper type handling and conversions when using ParamSource
       *      - only sources with matching value type (and Scale) can be connected
       *      - the usual conversion machinery also works for the joined function results
       * @todo WIP 10/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_TypeHandling()
        {
          auto f1 = [&](Time t){ return seconds<uint64_t>(t); };
          auto f2 = [&](Time t){ return seconds<float>(t);    };
          
          Parameter p1 = Parameter::forValue(1).build();
          Parameter p2 = Parameter::forValue(1.0f).build();
          
          auto s1 = wrapSource(f1);
          auto s2 = wrapSource(f2);
          
          CHECK (not p1.connect(s1));
          CHECK (not p1.connect(s2));
          
          CHECK (not p2.connect(s1));
          CHECK (    p2.connect(s2));
          
          CHECK (2.0 == p2.pullAt<double> (Time{FSecs(1)}));
          CHECK (2.5 == p2.pullAt<double> (Time{FSecs(3,2)}));
          CHECK (2   == p2.pullAt<uint>   (Time{FSecs(3,2)}));
          CHECK (1   == p2.getVal<int>());
        }
      
      
      /** @test verify that par::Scale conversions are applied in ParamSource evaluation
       *      - add converter to another base type (full domain)
       * @todo WIP 10/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_ScaleConversion()
        {
          //  Helper: invoke a parameter source (with base-value 0)
          auto pullAt = []<par_src SRC>
                          (SRC const& src, Time t)
                          {
                            using Res = SRC::Yield;
                            Res res;
                            src.joinAt (t, asValBuff(Res(0)), asValBuff(res));
                            return res;
                          };
          auto type = [&](auto& src) { return showType<decltype( pullAt(src, Time::ZERO) )>(); };
          auto time = [](int seconds){ return Time{FSecs(seconds)}; };
          
          
          // use an automation function with fractional values...
          auto f = [&](Time t){ return 2.5 * seconds<double>(t); };
          
          auto s1 = wrapSource(f);
          auto s2 = wrapSource(f).forType<uint>(); // adapt with type-conversion
          
          CHECK (type(s1) == "double"_expect);
          CHECK (type(s2) == "uint"_expect  );
          CHECK (2.5 == pullAt (s1, time(1)));
          CHECK (2u  == pullAt (s2, time(1)));
          
          CHECK (f(Time::MAX) == pullAt (s1, Time::MAX));
          CHECK (f(Time::MIN) == pullAt (s1, Time::MIN));
          CHECK (  _MAX<uint> == pullAt (s2, Time::MAX));
          CHECK (          0  == pullAt (s2, Time::MIN));
          
          // define a full parameter type, including scale
          Parameter p = Parameter::forType<int>()
                                  .cyclicWrap(-4, +4)
                                  .build();
          
          auto s3 = wrapSource(f).forType<int>(p);
          CHECK (type(s3) == "int"_expect );
          CHECK ( 3 == pullAt (s3, time(-2)));        // -5 wrapped
          CHECK (-2 == pullAt (s3, time(-1)));        // -2.5 truncated
          CHECK ( 0 == pullAt (s3, time( 0)));
          CHECK ( 2 == pullAt (s3, time(+1)));        // +2.5 truncated
          CHECK (-3 == pullAt (s3, time(+2)));        // +5 wrapped
          
          CHECK (-1 == pullAt (s3, Time::MAX));       // demonstrates type conversion with value-clamping
          CHECK ( 3 == (_MAX<int> - 4) % 8);
          CHECK (int64_t(_MAX<int>) < seconds<int64_t>(Time::MAX));
        }
      
      
      /** @test ensure that all flavours of ParamSource indeed implement the Provision interface
       * @todo WIP 10/26 🔁 define ⟶ implement
       */
      void
      verify_Provision_interface()
        {
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ParamSource_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
