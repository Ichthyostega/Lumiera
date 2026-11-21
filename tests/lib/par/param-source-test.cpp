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
#include "test/test-helper.hpp"
#include "lib/par/param-source.hpp"
#include "lib/par/parameter.hpp"
#include "lib/time/timevalue.hpp"

#include <string>
#include <limits>

using test::showType;
using test::roughEQ;
using std::string;


namespace lib {
namespace par {
namespace test{
  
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
   * @test verify buildup of (Automation)sources that implement the Provision
   *       interface and can be attached to a consumer, possibly in chains.
   *     - demonstrate the possible variations of the builder API
   *     - verify connection to a ParamSource and connection chains
   *     - verify type and scale conversions within a source.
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
      
      
      /** @test Illustrate different ways of creating a ParamSource:
       *      - wrap a function of time
       *      - chain-builder to attach to a secondary ParamSource
       *      - chain-builder to embed a secondary evaluation side-chain
       *      - chain-builder to add a (configurable) baseValue
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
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
          auto sc1 = wrapSource (fun);
          CHECK (6 == testEval (sc1, time( 2), 4));       // 4 + 2
          CHECK (1 == testEval (sc1, time(-1), 2));
          CHECK (2 == testEval (sc1, time( 0), 2));
          
          
           //------Case-2 : connect to a secondary source as overlay
          //
          auto sc2 = wrapSource(fun).withOverlay<int>(sc1);
          CHECK (8 == testEval (sc2, time( 2), 4));       // 4 + 2 + 2
          CHECK (0 == testEval (sc2, time(-1), 2));       // 2 +-1 +-1
          CHECK (2 == testEval (sc2, time( 0), 2));       // 2 + 0 + 0
          sc2.disconnect();
          CHECK (6 == testEval (sc2, time( 2), 4));       // 4 + 2
          CHECK (1 == testEval (sc2, time(-1), 2));       // 2 +-1
          CHECK (2 == testEval (sc2, time( 0), 2));       // 2 + 0
          
          
           //------Case-3 : embed a secondary side-chain source as overlay
          //
          auto sc3 = wrapSource(fun).withOverlay (wrapSource(fun));
          CHECK (8 == testEval (sc3, time( 2), 4));
          CHECK (0 == testEval (sc3, time(-1), 2));
          CHECK (2 == testEval (sc3, time( 0), 2));
          
          
           //------Case-4 : embed an additional base-value into the source
          //
          auto sc4 = wrapSource(fun).withBaseVal(3);
          CHECK (9 == testEval (sc4, time( 2), 4));       // 4 + 2 + 3
          CHECK (4 == testEval (sc4, time(-1), 2));       // 2 +-1 + 3
          CHECK (5 == testEval (sc4, time( 0), 2));       // 2 + 0 + 3
          sc4.setValFrom (asValBuff(5));
          CHECK (6 == testEval (sc4, time(-1), 2));       // 2 +-1 + 5
          CHECK (7 == testEval (sc4, time( 0), 2));       // 2 + 0 + 5
          
          
           //------Case-5 : embed just a fixed value into the source
          //
          auto sc5 = wrapValue(2.3);
          CHECK (5.5 == testEval (sc5, time(1), 3.2));
          CHECK (5.5 == testEval (sc5, time(2), 3.2));
          CHECK (6.6 == testEval (sc5, time(3), 4.3));
          sc5.setValFrom (asValBuff(5.5));
          CHECK (8.8 == testEval (sc5, time(3), 3.3));
          
          
           //------Case-6 : embed a copy of a Parameter's data and configuration
          //
          Parameter srcP = Parameter::forValue(5u).maxVal(9).build();
          //   build a source adapted to the precise type of Parameter srcP
          auto sc61 = wrapSource(fun).forType<uint>(srcP);
          srcP.connect(sc61);
          CHECK (5 == srcP.getVal<uint>());
          CHECK (6 == srcP.pullAt<uint>(time(1)));       // 5 + 1
          CHECK (9 == srcP.pullAt<uint>(time(5)));       // 5 + 5 clamped to maxVal 9
          
          VERIFY_FAIL ("value-type TY given at compile-time does not match the run-time type-ID stored in the actual Parameter"
                      , wrapSource<float>(srcP) );
          
          auto sc62 = wrapSource<uint>(srcP);
          CHECK (6 == testEval (sc62, time(1), 0u));
          CHECK (8 == testEval (sc62, time(1), 2u));     // baseVal 2 + (5 + time(1))
          CHECK (9 == testEval (sc62, time(1), 4u));     // baseVal 4 + (5 + time(1)) clamped to maxVal 9
          
          // sc62 is really a copy of srcP's data
          sc62.setValFrom (asValBuff(1u));
          CHECK (1 == testEval (sc62, time(0), 0u));
          CHECK (7 == testEval (sc62, time(2), 4u));     // baseVal 4 + (1 + time(2))
          CHECK (5 == srcP.getVal<uint>());              // srcP still holds the original value 5
          
          sc62.disconnect();
          CHECK (5 == testEval (sc62, time(2), 4u));     // baseVal 4 + (1 + no-overlay)
          CHECK (7 == srcP.pullAt<uint>(time(2)));       // 5 + 2   (srcP is still connected to the source)
          
          
           //------Case-7 : delegate all functionality to another source
          //
          auto sc7 = wrapSource<uint>(sc62)              // connect per reference to sc62 from previous case
                          .forType<float>();             // note: a type conversion to float layered on top
          CHECK (5.0f == testEval (sc7, time(2), 4.0f)); // see above: delegates evaluation to sc62 but converts result to float
          
          // now manipulate the source....
          sc62.setValFrom (asValBuff(2u));
          CHECK (6.0f == testEval (sc7, time(2), 4.0f));
          sc62.connect(sc61);
          CHECK (8.0f == testEval (sc7, time(2), 4.0f)); // baseVal 4.0 + float( 2u + time(2) )
          CHECK (9.0f == testEval (sc7, time(8),  0.f)); //         clamped to maxVal 9 in sc62
          CHECK (9.0f == testEval (sc7, time(10), 0.f)); //         clamped to maxVal 9 already in the source sc61 connected to sc62
          CHECK (12.f == testEval (sc7, time(2), 8.0f)); //     NOT clamped, since sc62 yields 4.0 (< maxVal); 8.0 is added in the float-converter (which has no maxVal)
        }
      
      
      
      /** @test verify connecting sources and parameters,
       *        and how to chain and combine several ParamSource.
       *      - pulling (evaluating) a parameter without source will yield the constant paramVal.
       *      - since a Parameter implements the par::Provision interface, it can be used as
       *        "source", allowing to chain parameters and propagate automation through the chain.
       *      - connection to a source requires a matching parameter-type at both sides, otherwise
       *        the connection will not be established
       *      - a given source function thus often needs to be adapted with a type or Scale conversion,
       *        in order to be acceptable as automation source
       *      - pull-evaluations are propagated through a chain of source connections
       *      - all evaluations are pure functions, without side effect
       *      - source connections can be rewired dynamically
       *      - but even Parameter sources can be chained themselves, as they also implement
       *        the par::Provision interface; doing so requires to build an adapted new source,
       *        with additional storage for the chain connection. Type/Scale conversions are included.
       *      - such chained sources can also be reconnected and rewired dynamically
       *      - a parameter source can be outfitted with an additional baseValue,
       *        which allows to tweak the base calibration of an automation source.
       * @todo WIP 10/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_Connection()
        {
          auto f1 = [&](Time t){ return 0.5*seconds<double>(t);};
          
          Parameter p1 = Parameter::forValue(1.0f).build();
          Parameter p2 = Parameter::forValue(2.0f).build();
          
          auto time = [](int seconds){ return Time{FSecs(seconds)}; };
          
          // without source, "evaluation" equals to invoking the getter
          CHECK ( 1.0f == p1.getVal<float>());
          CHECK ( 1.0f == p1.pullAt<float>(time(1)));
          CHECK ( 1.0f == p1.pullAt<float>(time(2)));
          CHECK ( 1    == p1.pullAt<int>  (time(2)));
          
          p1.setVal<uint>(3);
          CHECK ( 3.0f == p1.pullAt<float>(time(2)));
          CHECK ( 3.0f == p1.getVal<float>());
          
          
          // a parameter can act as "source" for another parameter
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK ( 2.0f == p2.pullAt<float>(time(1)));
          CHECK (p2.connect(p1));
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK ( 5.0f == p2.pullAt<float>(time(1)));
          CHECK ( 5.0f == p2.pullAt<float>(time(2)));
          
          p1.setVal<uint>(10);
          CHECK (10.0f == p1.getVal<float>());
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK (12.0f == p2.pullAt<float>(time(1)));
          CHECK (12.0f == p2.pullAt<float>(time(2)));
          
          
          // create a source from a function that yields doubles
          auto s0 = wrapSource(f1);
          double val{1};
          s0.joinAt (time(1), asValBuff(val), asValBuff(val));
          CHECK (1.5 == val);
          CHECK (0.5 == f1(time(1)));
          
          
          // can not connect to an incompatible source (double -> float)
          CHECK (not p1.connect(s0));
          
          // but can connect to a type-adapted source
          auto s1 = wrapSource(f1).forType<float>();
          CHECK (p1.connect(s1));
          CHECK (10.0f == p1.getVal<float>());
          CHECK (10.5f == p1.pullAt<float>(time(1)));
          CHECK (11.0f == p1.pullAt<float>(time(2)));
          CHECK (11.5f == p1.pullAt<float>(time(3)));
          
          // pull is propagated through a chain of connections
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK (12.0f == p2.pullAt<float>(time(0)));
          CHECK (12.5f == p2.pullAt<float>(time(1)));
          CHECK (13.0f == p2.pullAt<float>(time(2)));
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          
          // can always use value conversions at output side
          CHECK (13    == p2.pullAt<uint> (time(3)));
          
          // the base values in the chain are included
          p1.setVal(20);
          CHECK (23.5f == p2.pullAt<float>(time(3)));
          p2.setVal(5);
          CHECK (26.5f == p2.pullAt<float>(time(3)));
          CHECK (25.5f == p2.pullAt<float>(time(1)));
          p1.setVal(10);
          p2.setVal(2);
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          
          
          // can change the wiring dynamically
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          p1.disconnect();
          CHECK (12.0f == p2.pullAt<float>(time(3)));
          CHECK (12.0f == p2.pullAt<float>(time(1)));
          CHECK (p1.connect(s1));
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          CHECK (12.5f == p2.pullAt<float>(time(1)));
          
          // create an entirely different source...
          auto f2 = [&](Time t){ return seconds<int64_t>(t);   };
          auto s2 = wrapSource(f2).forType<float>();
          CHECK (p1.connect(s2));
          CHECK (15.0f == p2.pullAt<float>(time(3)));
          CHECK (14.0f == p2.pullAt<float>(time(2)));
          CHECK (14.0f == p2.pullAt<float>(Time{FSecs{5,2}}));
          
          // several consumers pulling the same source
          CHECK (p2.connect(s2));
          CHECK ( 5.0f == p2.pullAt<float>(time(3)));
          CHECK (13.0f == p1.pullAt<float>(time(3)));
          CHECK (p1.connect(p2));
          CHECK ( 5.0f == p2.pullAt<float>(time(3)));
          CHECK (15.0f == p1.pullAt<float>(time(3)));
          CHECK (p1.connect(s1));
          CHECK ( 5.0f == p2.pullAt<float>(time(3)));
          CHECK (11.5f == p1.pullAt<float>(time(3)));
          CHECK ( 4.0f == p2.pullAt<float>(Time{FSecs{5,2}}));   //  2.0 + 2.5 truncated
          CHECK (11.25f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0 + 2.5*0.5
          
          
          // each pull is an independent evaluation (threadsafe, no caching)
          uint cnt{0};
          auto fTr = [&](Time t){ ++cnt; return seconds<float>(t); };
          auto sTr = wrapSource(fTr);
          CHECK (p1.connect(sTr));
          CHECK (10.0f == p1.getVal<float>());
          CHECK (0 == cnt);
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (1 == cnt);
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (2 == cnt);
          CHECK (p2.connect(p1));
          CHECK (16.0f == p2.pullAt<float>(time(4)));
          CHECK (3 == cnt);
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (4 == cnt);
          CHECK (p2.connect(sTr));
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (5 == cnt);
          CHECK ( 6.0f == p2.pullAt<float>(time(4)));
          CHECK (6 == cnt);
          
          
          // can create a chainable source
          auto s2i = wrapSource(f2);                             // f2: Time ⟼ int64_t
          auto sc = wrapSource(f1)                               // f1: Time ⟼ double
                      .withOverlay<int64_t>(s2i)                 // f1 join f2 ⟼ double
                      .forType<float>();                         // scale-conv ⟼ float
          CHECK (p1.connect(sc));
          CHECK (p2.connect(s2));
          CHECK (10.0f == p1.getVal<float>());
          CHECK (11.5f == p1.pullAt<float>(time(1)));            // 10.0f + 1.0*0.5 + 1
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK ( 3.0f == p2.pullAt<float>(time(1)));            //  2.0f           + 1
          
          CHECK (11.5f == p1.pullAt<float>(time(1)));
          CHECK (13.0f == p1.pullAt<float>(time(2)));
          CHECK (14.5f == p1.pullAt<float>(time(3)));
          CHECK (13.25f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0f + 2.5*0.5 + 2+½ truncated
          CHECK ( 4.0f == p2.pullAt<float>(Time{FSecs{5,2}}));   //  2.0f +           2+½ truncated
          
          sc.disconnect();
          CHECK (10.5f == p1.pullAt<float>(time(1)));            // 10.0f + 1.0*0.5
          CHECK (11.0f == p1.pullAt<float>(time(2)));            // 10.0f + 2.0*0.5
          
          // the run-time type marker in the overlay-source must match
          VERIFY_FAIL ("value-type TY given at compile-time does not match the run-time type-ID"
                      , wrapSource(f1).withOverlay<int64_t>(s2) );   // note: s2 was adapted to yield float values, not int64_t
          
          // can not connect to an incompatible source
          CHECK(not sc.connect(s1));
          // create yet another parameter with compatible type and use that as "source"
          Parameter pi64 = Parameter::forType<int64_t>().withValue(-1).build();
          CHECK(sc.connect(pi64));
          CHECK ( 9.5f == p1.pullAt<float>(time(1)));            // 10.0f + 1.0*0.5 + -1
          CHECK (10.0f == p1.pullAt<float>(time(2)));            // 10.0f + 2.0*0.5 + -1
          CHECK (10.5f == p1.pullAt<float>(time(3)));            // 10.0f + 3.0*0.5 + -1
          pi64.setVal(50);
          CHECK (61.5f == p1.pullAt<float>(time(3)));            // 10.0f + 3.0*0.5 + 50
          // while s2 is not affected from being disconnected;
          // it is still connected to p2
          CHECK ( 3.0f == p2.pullAt<float>(time(1)));            //  2.0f           + 1
          
          
          
          // build a chainable source with additional adjustment value
          auto sv = wrapSource(f1)                               // f1:   Time ⟼ double
                      .withOverlay<int64_t>(s2i)                 // f1 join f2 ⟼ double
                      .withBaseVal(5.0)                          //   +baseVal ⟼ double
                      .forType<float>();                         // scale-conv ⟼ float
          CHECK (p1.connect(sv));
          // now there are two distinct adjustable values in the chain...
          CHECK (10.0f == p1.getVal<float>());
          ValStorage buffer;
          sv.extractInto (buffer);
          CHECK ( 5.0f == asValue<float>(buffer));               // note: treated by the float-conversion
                                                                //    ╭──────────────────────────────────  param-value from p1 (float)
                                                               //     │      ╭───────────────────────────  baseVal layer (double)
                                                              //      │      │       ╭───────────────────  feed functor from f1(t) (double)
                                                             //       │      │       │      ╭────────────  overlay-source from f2 (int64_t)
                                                            //        ▼      ▼       ▼      ▼
          CHECK (15.0f == p1.pullAt<float>(time(0)));            // 10.0f + 5.0 + 0.0*0.5 + 0
          CHECK (16.5f == p1.pullAt<float>(time(1)));            // 10.0f + 5.0 + 1.0*0.5 + 1
          CHECK (18.0f == p1.pullAt<float>(time(2)));            // 10.0f + 5.0 + 2.0*0.5 + 2
          CHECK (18.25f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0f + 5.0 + 2.5*0.5 + 2+½ truncated
          
          // can change baseVal in the source...
          sv.setValFrom (asValBuff(2.3));
          CHECK (15.55f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0f + 2.3 + 2.5*0.5 + 2+½ truncated
        }
      
      
      
      
      /** @test verify proper type handling and conversions when using ParamSource
       *      - only sources with matching value type (and Scale) can be connected
       *      - the usual conversion machinery also works for the joined function results
       *      - several type conversions can be chained and will be processed in order of definition
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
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
          
          // layer a type-conversion adaptor on top
          auto s3 = wrapSource(f1).forType<int>();
          CHECK (p1.connect(s3));
          CHECK (2 == p1.pullAt<int> (Time{FSecs(1)}));
          CHECK (2 == p1.pullAt<int> (Time{FSecs(3,2)}));
          CHECK (_MAX<int> == p1.pullAt<int> (Time::MAX));
          
          // several conversions applied in well defined order
          auto s4 = wrapSource(f1).withOverlay<float>(s2).forType<float>();
          CHECK (p2.connect(s4));
          CHECK (3.0f == p2.pullAt<float> (Time{FSecs(1)}));     // p2.val + f1(1) + f2(1)
          CHECK (3.0f == p2.pullAt<float> (Time{FSecs(3,2)}));   // overlay s2 is converted float -> uint64_t prior to joining
          
          auto s5 = wrapSource(f1).forType<float>().withOverlay<float>(s2);
          CHECK (p2.connect(s5));                                // now f1 is converted to float prior to applying overlay s2
          CHECK (3.0f == p2.pullAt<float> (Time{FSecs(1)}));
          CHECK (3.5f == p2.pullAt<float> (Time{FSecs(3,2)}));   // 1.0f + float(uint64t(1½)) + 1.5f
        }
      
      
      /** @test verify that par::Scale conversions are applied in ParamSource evaluation
       *      - add converter to another base type (full domain)
       *      - use a Parameter with complex Scale definition as _prototype_
       *      - adapt a source to mark it as _number factor_
       *      - mark a source as logarithmic and then chain with a further
       *        conversion to transform into an exponential factor.
       * @todo WIP 10/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_ScaleConversion()
        {
          //  Helper: invoke a parameter source (with base-value 0)
          auto pullAt = []<par_src SRC>
                          (SRC const& src, Time t)
                          {
                            using Res = SRC::Yield;
                            Res neutral = src.getType().template getScale<Res>().getNeutral();
                            Res res;
                            src.joinAt (t, asValBuff(neutral), asValBuff(res));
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
          
          // use this parameter as "prototype" for a type conversion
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
          
          // adapt the feed scale to be marked as number factor
          auto s4 = wrapSource(f).markAsFactor();
          CHECK (type(s4) == "double"_expect );
          ScaleID<double> s1ID = s1.getType().getScaleID<double>();
          ScaleID<double> s4ID = s4.getType().getScaleID<double>();
          CHECK (s4ID != s1ID);
          Scale<double> const& s1scale = ScaleRegistry::getScale(s1ID);
          Scale<double> const& s4scale = ScaleRegistry::getScale(s4ID);
          CHECK (not s1scale.isFactor());
          CHECK (    s4scale.isFactor());
          
          // register scales with binary log values and another as uint number factor
          auto binLog = ScaleRegistry::registerScale(Scale<double>{.metric = BIN});
          auto linFak = ScaleRegistry::registerScale(Scale<uint>{.neutral = 1u});
          // create a logarithmic feed and then convert to exponentials
          auto s5 = wrapSource(f)
                        .markAs(binLog)               // marks raw numbers as metric ≡ BIN
                        .forScale(linFak);            // performs an actual conversion BIN -> LIN (and double -> uint)
          CHECK (type(s5) == "uint"_expect );
          CHECK (   1 == pullAt (s5, time(0)));       // time(0) ≡ 0   -> 2^0 ≡ 1
          CHECK (   5 == pullAt (s5, time(1)));       // time(0) ≡ 2.5 -> 2^2.5 ≡ 5.656854 truncated to uint
          CHECK (  32 == pullAt (s5, time(2)));       // time(0) ≡ 5   -> 2^5   ≡ 32
          CHECK ( 181 == pullAt (s5, time(3)));
          CHECK (1024 == pullAt (s5, time(4)));
        }
      
      
      
      /** @test ensure that all flavours of ParamSource indeed implement the Provision interface
       *      - employ a λ-vocabulary that focuses on the characteristics of a Provision
       *      - for each case verify the following aspects...
       *        + the actual compile-time type (of the join operation)
       *        + the Scale, as exposed at runtime via the TypeID
       *        + perform the join() operation with several time values
       *        + use the getter functionality
       *        + check if the value can be changed
       *        + possibly change connection to a overlay Provision
       *      - the cases are selected such as to cover all relevant
       *        top-level Layers of the ParamSource Layer stack:
       *        + build a source to wrap a simple function
       *        + add a converter layer
       *        + use a conformer layer
       *        + use an additional base value
       *        + integrate a delegate chain-feed
       *        + directly embed a chain-feed
       *        + use a value as source (with setter)
       *        + use a value with conversion layers
       *        + copy and embed settings from a parameter
       *        + proxy to another source
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_Provision_interface()
        { // provide a vocabulary
          auto join  = []<par_src SRC>
                       (SRC const& src, Time t, auto baseVal)
                          {
                            using Res = SRC::Yield;
                            Res val(baseVal);
                            Res res{};
                            src.joinAt (t, asValBuff(val), asValBuff(res)); // ◁───────────────────┨ invoke the join()-operation at time t with a baseVal
                            return res;
                          };
          auto scale = []<par_src SRC>
                       (SRC const& src) -> string
                          {
                            using Res = SRC::Yield;
                            Scale<Res> scale = src.getType().template getScale<Res>();
                            return string(scale); // ◁─────────────────────────────────────────────┨ extract the Scale from the param-type and render to string
                          };
          auto get   = []<par_src SRC>
                       (SRC const& src)
                          {
                            using Res = SRC::Yield;
                            Res res{};
                            src.extractInto (asValBuff(res)); // ◁─────────────────────────────────┨ invoke the getter operation Provision::extractInto()
                            return res;
                          };
          auto mut   = []<par_src SRC>
                       (SRC & src, auto change)
                          {
                            using Res = SRC::Yield;
                            Res val(change);
                            Res res{};
                            src.setValFrom (asValBuff(val));  // ◁─────────────────────────────────┨ invoke the setter operation Provision::setvalFrom()
                            src.extractInto (asValBuff(res));//  ◁─────────────────────────────────┨ then read back the "value" via the getter operation
                            return res;
                          };
          auto type  = [&](auto& src) { return showType<decltype( join(src, Time::ZERO, 0) )>(); };
          
          
          // use a function Time ⟼ double as automation source
          auto f1 = [&](Time t){ return 1.5 * seconds<double>(t); };
          auto f2 = [&](Time t){ return -.5 * seconds<double>(t); };
          
          Time time0  = Time::ZERO;
          Time time1  = Time{0,1};
          Time time2  = Time{0,2};
          Time time3  = Time{0,3};
          CHECK (  0 == f1(time0));
          CHECK (1.5 == f1(time1));
          CHECK (3.0 == f1(time2));
          CHECK (4.5 == f1(time3));
          CHECK (-.5 == f2(time1));
          
          
            //-Case-0-----simple-function-----
           //
          auto src0 = wrapSource (f1);
          
          CHECK (type(src0) == "double"_expect);
          CHECK (scale(src0) == "Scale<double>{LIN| ∅ }"_expect);
          
          CHECK (2.3 + 1.5*0 == join (src0, time0, 2.3));
          CHECK (2.3 + 1.5*1 == join (src0, time1, 2.3));
          CHECK (5.5 + 1.5*2 == join (src0, time2, 5.5));
          
          CHECK (0.0 == get (src0));
          CHECK (not src0.canAdapt());
          CHECK (not src0.connect(src0));
          VERIFY_FAIL ("Parameter not adjustable"
                      , mut(src0, 5) );
          
          
            //-Case-1-----function-with-converter-----
           //
          auto p_int_cyc = Parameter::forType<int>()
                                     .cyclicWrap(2,6)
                                     .build();
          CHECK (2 == p_int_cyc.getVal<int>());
          p_int_cyc.setVal(7);
          CHECK (3 == p_int_cyc.getVal<int>());
          
          // use that parameter as "prototype" to define a type conversion
          auto src1 = wrapSource (f1)
                        .forType<int>(p_int_cyc);
          
          CHECK (type(src1) == "int"_expect);
          CHECK (scale(src1) == "Scale<int>{LIN| minVal:2 maxVal:6 cyclic}"_expect);
          
          CHECK (2 == join (src1, time0, 2));        // 2 + int(1.5*0) ⟼ 2
          CHECK (3 == join (src1, time1, 2));        // 2 + int(1.5*1) ⟼ 3
          CHECK (4 == join (src1, time2, 5));        // 5 + int(1.5*2) ⟼ 8 ↻ wrap to 2+2
          
          CHECK (4 == get (src1));                   // int(0.0)       ⟼ 2-2 ↻ wrap to 6-2 ≡ 4
          CHECK (not src1.canAdapt());
          CHECK (not src1.connect(src1));
          VERIFY_FAIL ("Parameter not adjustable"
                      , mut(src1, 5) );
          
          
            //-Case-2-----function-with-conformer-----
           //
          auto p_dec_min = Parameter::forType<double>()
                                     .useDecibelMetric()
                                     .minVal(3)
                                     .build();
          CHECK (3.0 == p_dec_min.getVal<int>());
          p_int_cyc.setVal(-5);
          CHECK (3.0 == p_dec_min.getVal<int>());
          CHECK (DEC == static_cast<Provision&>(p_dec_min).getType().getScale<double>().metric);
          
          // define a source that is just _marked_ with this scale
          auto src2 = wrapSource(f1)
                        .markAs (p_dec_min);
          
          CHECK (type(src2) == "double"_expect);
          CHECK (scale(src2) == "Scale<double>{DEC| minVal:3}"_expect);
          
          CHECK (3.0         == join (src2, time0, 2.3));  // overruled by the minVal
          CHECK (2.3 + 1.5*1 == join (src2, time1, 2.3));
          CHECK (5.5 + 1.5*2 == join (src2, time2, 5.5));
          
          CHECK (3.0 == get (src2));
          CHECK (not src2.canAdapt());
          CHECK (not src2.connect(src2));
          VERIFY_FAIL ("Parameter not adjustable"
                      , mut(src2, 5) );
          
          // as aside : what can be done with this setup?
          auto p_double = Parameter::forValue(1.0).markAsFactor().build();
          auto src2a = wrapSource(src2).forType<double>(p_double);
          CHECK (p_double.connect(src2a));
          CHECK (p_double.getVal<double>()      ==  1.0               ); // here the "value" is a base factor
          CHECK (p_double.pullAt<double>(time0) == "1.9952623"_expect ); // +3dB (clamped by minVal)
          CHECK (p_double.pullAt<double>(time1) == "1.9952623"_expect );
          CHECK (p_double.pullAt<double>(time2) == "1.9952623"_expect );
          CHECK (p_double.pullAt<double>(time3) == "2.8183829"_expect ); // +4.5dB ≙ 10^0.45
          
          
            //-Case-3-----apply-base-value------
           //
          auto src3 = wrapSource(f1)
                        .withBaseVal(5.5);
          
          CHECK (type(src3) == "double"_expect);
          CHECK (scale(src3) == "Scale<double>{LIN| ∅ }"_expect);
          
          CHECK (2.3 + 5.5 + 1.5*0 == join (src3, time0, 2.3));
          CHECK (2.3 + 5.5 + 1.5*1 == join (src3, time1, 2.3));
          CHECK (2.3 + 5.5 + 1.5*2 == join (src3, time2, 2.3));
          
          CHECK (5.5 == get (src3));
          CHECK (src3.canAdapt());
          CHECK (8.8 == mut (src3, 8.8));
          CHECK (2.3 + 8.8 + 1.5*1 == join (src3, time1, 2.3));
          CHECK (2.3 + 8.8 + 1.5*2 == join (src3, time2, 2.3));
          CHECK (6.7 + 8.8 + 1.5*3 == join (src3, time3, 6.7));
          
          CHECK (not src3.connect(src3));
          
          
            //-Case-4-----delegate-chain-feed-----
           //
          auto chain = wrapSource(f2)
                         .withBaseVal(4.2);
          auto src4  = wrapSource(f1)
                         .withOverlay<double>(chain);
          
          CHECK (type(src4) == "double"_expect);
          CHECK (type(chain) == "double"_expect);
          CHECK (scale(src4) == "Scale<double>{LIN| ∅ }"_expect);
          
          CHECK (4.2 - 0.5*0 == join (chain, time0, 0 ));
          CHECK (4.2 - 0.5*1 == join (chain, time1, 0 ));
          CHECK (4.2 - 0.5*2 == join (chain, time2, 0 ));
          
          CHECK (2.3 + 1.5*0 + 4.2 - 0.5*0 == join (src4, time0, 2.3));
          CHECK (2.3 + 1.5*1 + 4.2 - 0.5*1 == join (src4, time1, 2.3));
          CHECK (2.3 + 1.5*2 + 4.2 - 0.5*2 == join (src4, time2, 2.3));
          
          CHECK (chain.canAdapt());
          CHECK (5.5         == mut (chain, 5.5));
          CHECK (5.5 - 0.5*2 == join (chain, time2, 0 ));
          
          CHECK (2.3 + 1.5*2 + 5.5 - 0.5*2 == join (src4, time2, 2.3));
          CHECK (2.3 + 1.5*3 + 5.5 - 0.5*3 == join (src4, time3, 2.3));
          CHECK (8.8 + 1.5*3 + 5.5 - 0.5*3 == join (src4, time3, 8.8));

          CHECK (5.5 == get (src4));
          CHECK (5.5 == get (chain));
          CHECK (1.1 == mut (chain, 1.1));
          CHECK (1.1 == get (chain));
          CHECK (1.1 == get (src4));
          CHECK (not src4.canAdapt());
          VERIFY_FAIL ("Parameter not adjustable"
                      , mut(src4, 5) );
          
          CHECK (src4.connect(src4));
          // evaluating now would provoke a stackoverflow :-)
          src4.disconnect();
          // now it behaves like a simple function without overlay
          CHECK (0.0         == get  (src4));
          CHECK (2.3 + 1.5*0 == join (src4, time0, 2.3));
          CHECK (2.3 + 1.5*1 == join (src4, time1, 2.3));
          CHECK (2.3 + 1.5*2 == join (src4, time2, 2.3));
          
          CHECK (src4.connect(chain));
          CHECK (1.1 == get  (src4));
          CHECK (2.3 + 1.5*2 + 1.1 - 0.5*2 == join (src4, time2, 2.3));
          CHECK (2.3 + 1.5*3 + 1.1 - 0.5*3 == join (src4, time3, 2.3));
          
          auto px = Parameter::forValue(8.1).build();
          CHECK (src4.connect(px));
          CHECK (8.1 == get (src4));
          CHECK (2.3 + 1.5*2 + 8.1 + 0     == join (src4, time2, 2.3));
          CHECK (2.3 + 1.5*3 + 8.1 + 0     == join (src4, time3, 2.3));
          
          
            //-Case-5-----embedded-chain-feed-----
           //
          auto src5  = wrapSource(f1)
                         .withOverlay(
                           wrapSource(f2)
                             .withBaseVal(4.2));
          
          CHECK (type(src5) == "double"_expect);
          CHECK (scale(src5) == "Scale<double>{LIN| ∅ }"_expect);
          
          CHECK (2.3 + 1.5*0 + 4.2 - 0.5*0 == join (src5, time0, 2.3));
          CHECK (2.3 + 1.5*1 + 4.2 - 0.5*1 == join (src5, time1, 2.3));
          CHECK (2.3 + 1.5*2 + 4.2 - 0.5*2 == join (src5, time2, 2.3));
          CHECK (7.7 + 1.5*3 + 4.2 - 0.5*3 == join (src5, time3, 7.7));
          
          CHECK (4.2 == get (src5));
          CHECK (not src5.canAdapt());
          CHECK (not src5.connect(src5));
          VERIFY_FAIL ("Parameter not adjustable"
                      , mut(src5, 5) );
          
          
            //-Case-6-----embedded-value-----
           //
          auto src6 = wrapValue(5u);
          
          CHECK (type(src6) == "uint"_expect);
          CHECK (scale(src6) == "Scale<uint>{LIN| ∅ }"_expect);

          CHECK (3 + 5u == join (src6, time0, 3 ));
          CHECK (3 + 5u == join (src6, time1, 3 ));
          
          CHECK (5u == get (src6));
          CHECK (src6.canAdapt());
          CHECK (8u == mut (src6, 8));
          CHECK (3 + 8u == join (src6, time2, 3 ));
          
          CHECK (not src6.connect(src6));
          
          
            //-Case-7-----embedded-value-with-converter-----
           //
          auto src7 = wrapValue(6.0)
                        .markAs (p_dec_min)
                        .forType<double>(p_double);
          
          CHECK (type(src7) == "double"_expect);
          CHECK (scale(src7) == "Scale<double>{FAC|}"_expect);
          
          CHECK (roughEQ (3.9810717, join(src7, time0, 1.0)));   // +6dB
          CHECK (roughEQ (3.9810717, join(src7, time1, 1.0)));   //  (and not time dependent)
          
          CHECK (roughEQ (3.9810717, get (src7)));
          CHECK (src7.canAdapt());
          CHECK (roughEQ (7.9432823, mut (src7, 9)));            // set to +9dB ≈ factor 8
          CHECK (roughEQ (7.9432823, join(src7, time1, 1.0)));   //
          CHECK (roughEQ (1.9952623, mut (src7, 0)));            // here the minVal activates, so we get +3dB ≈ factor 2
          
          CHECK (not src7.connect(src7));
          
          
            //-Case-8-----copy-of-parameter-config-----
           //
          auto parD = Parameter::forType<double>().build();
          auto src8 = wrapSource<double> (parD);
          
          CHECK (type(src5) == "double"_expect);
          CHECK (scale(src5) == "Scale<double>{LIN| ∅ }"_expect);
          
          CHECK (2.3 == join(src8, time1, 2.3));
          CHECK (0.0 == get (src8));
          CHECK (src8.canAdapt());
          CHECK (3.2 == mut(src8, 3.2));
          CHECK (5.5 == join(src8, time1, 2.3));
          // note: src8 holds an independent copy...
          CHECK (0.0 == parD.getVal<double>());
          
          // can connect to another source...
          CHECK (src8.connect(src0));
          CHECK (2.3 + 3.2 + 1.5*0 == join (src8, time0, 2.3));
          CHECK (2.3 + 3.2 + 1.5*1 == join (src8, time1, 2.3));
          CHECK (2.3 + 3.2 + 1.5*2 == join (src8, time2, 2.3));
          // ...while the original p8 is not connected to anything
          CHECK (not parD.getSource());
          src8.disconnect();
          CHECK (2.3 + 3.2         == join (src8, time1, 2.3));
          
          
            //-Case-9-----proxy-source-----
           //
          auto src9 = wrapSource(src8);
          
          CHECK (type(src9) == "double"_expect);
          CHECK (scale(src9) == "Scale<double>{LIN| ∅ }"_expect);
          
          CHECK (2.3 + 3.2         == join (src9, time1, 2.3));
          CHECK (src8.connect(src0));
          CHECK (2.3 + 3.2 + 1.5*0 == join (src9, time0, 2.3));
          CHECK (2.3 + 3.2 + 1.5*1 == join (src9, time1, 2.3));
          CHECK (2.3 + 3.2 + 1.5*2 == join (src9, time2, 2.3));
          
          CHECK (3.2 == get (src9));
          CHECK (not src9.canAdapt());
          VERIFY_FAIL ("Parameter not adjustable"
                      , mut(src9, 5.5));
          
          src9.disconnect();
          CHECK (0.0 == get (src9));
          CHECK (2.3 == join (src9, time1, 2.3));
          
          CHECK (src9.connect(chain));
          CHECK (1.1 == get(chain));
          CHECK (1.1 == get (src9));
          CHECK (2.3 + 1.1 - 0.5*0 == join (src9, time0, 2.3));
          CHECK (2.3 + 1.1 - 0.5*1 == join (src9, time1, 2.3));
          CHECK (2.3 + 1.1 - 0.5*2 == join (src9, time2, 2.3));
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ParamSource_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
