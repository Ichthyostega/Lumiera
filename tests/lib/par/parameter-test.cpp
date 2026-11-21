/*
  Parameter(Test)  -  verify generic parameter values

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file parameter-test.cpp
 ** unit test \ref Parameter_test
 */


#include "test/run.hpp"
#include "test/test-helper.hpp"
#include "lib/par/parameter.hpp"
#include "lib/par/param-source.hpp"

using test::roughEQ;
using util::isSameObject;
using lib::time::FSecs;


namespace lib {
namespace par {
namespace test{
  
  namespace { // Notation helpers....
    
    template<typename NUM>
    constexpr NUM _MAX = std::numeric_limits<NUM>::max();
    
    template<typename NUM>
    constexpr NUM _MIN = std::numeric_limits<NUM>::lowest();
    
  }//(End)helpers
  
  
  
  
  
  
  /********************************************************//**
   * @test cover properties of generic parameter containers.
   *     - the builder notation do define parameters
   *     - the (opaque) type and type conversions
   *     - how parameter automation is integrated
   */
  class Parameter_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          simpleUsage();
          verify_Builder();
          verify_Identity();
          verify_ParamType();
          verify_Automation();
        }
      
      
      void
      simpleUsage()
        {
          CHECK (sizeof(Parameter) <= 4 * sizeof(void*));
          CHECK (BASETYPE_MAX_SIZ <= sizeof(ValStorage));
          
          Parameter par = Parameter::forType<int>().build();
          CHECK (0 == par.getVal<int>());
          
          par.setVal (12.3);
          CHECK (12 == par.getVal<int>());
          CHECK (12u == par.getVal<uint64_t>());
          CHECK (12.0 == par.getVal<double>());
          CHECK (true == par.getVal<bool>());
        }
      
      
      /** @test explore ways to define a parameter...
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_Builder()
        {
          // build a simple float-parameter
          Parameter p1 = Parameter::forValue(123.45f).build();
          CHECK (123.45f == p1.getVal<float>());
          
          p1.setVal (12u);
          CHECK (12.0 == p1.getVal<double>());
          
          // remould into a double parameter with value limit
          Parameter p2 = Parameter::from<double>(p1)
                                   .maxVal (sqrt(2))
                                   .build();
          
          CHECK (sqrt(2) == p2.getVal<double>());
          CHECK (roughEQ (1.41421, p2.getVal<float>()));
          
          p2.setVal (100);
          CHECK (sqrt(2) == p2.getVal<double>());
          p2.setVal (-10);
          CHECK (    -10 == p2.getVal<double>());
          
          // clone again, but re-use the scale / value-limit
          Parameter p3 = Parameter::from<double>(p2)
                                   .withValue (1000)
                                   .build();
          
          CHECK (sqrt(2) == p3.getVal<double>());
          CHECK (    -10 == p2.getVal<double>());
          
          // remould starting from prototype with different type
          Parameter p4 =  Parameter::from<int64_t>(p3)
                                    .build();
          
          CHECK (sqrt(2) == p3.getVal<double>());
          CHECK (    1.0 == p4.getVal<double>());
          p4.setVal (-5.5);
          CHECK (    -5  == p4.getVal<int64_t>());
          p4.setVal (5000);
          CHECK (    +1  == p4.getVal<int64_t>());
          
          // build a limited scale
          Parameter p5 = Parameter::forType<uint>()
                                   .limited(5, 10)
                                   .build();
          
          CHECK ( 5 == p5.getVal<int>());
          p5.setVal (12u);
          CHECK (10 == p5.getVal<uint>());
          p5.setVal (-22);
          CHECK ( 5 == p5.getVal<int64_t>());
          p5.setVal (7.1);
          CHECK ( 7 == p5.getVal<uint64_t>());
          
          
          // build a cyclic wrapping scale
          Parameter p6 = Parameter::forType<int>()
                                   .cyclicWrap(-180, 180)
                                   .withValue(361)
                                   .build();
          
          CHECK ( 1 == p6.getVal<int>());
          p6.setVal (270u);
          CHECK (-90 == p6.getVal<int>());
          p6.setVal (23.5);
          CHECK (23 == p6.getVal<uint64_t>());
          
          
          // create a derived parameter with logarithmic scale
          CHECK (-10 == p2.getVal<double>());
          Parameter p7 = Parameter::from<float>(p2)      // note: first converting everything to float
                                   .useBinLogMetric()    // then transform all settings to a 2-log scale
                                   .build();
          
          CHECK (_MIN<float> == p7.getVal<float>());     // value -10 (from p2) can not be represented as logarithm
          p7.setVal(10000);
          CHECK (roughEQ (0.5f, p7.getVal<float>()));    // note: the maxVal ≡ √2 was transformed to log2
          
          // Metric is relevant for automation
          auto fixedValSource = wrapValue(0.5)           // build a ParamSource that yields a fixed value 2
                                   .markAsFactor()       // mark it as numeric factor (so that it combines with logarithms)
                                   .forType<float>(p7);  // add a type converter to the type/scale of Parameter p7

          p7.connect(fixedValSource);                    // at this connection, factor 0.5 becomes binary log -1
          CHECK (roughEQ ( 0.5f, p7.getVal<float>()));   // so the *value* of p7 is still 0.5
          CHECK (roughEQ (-0.5f, p7.pullAt<float>(Time::ZERO)));
        }                                                // yet the *evaluation* of the source yields an overlay of -1
      
      
      
      /** @test equality and instance identity
       *      - demonstrate copy and assignment
       *      - validate that copies have independent state
       * @todo planned as of 10/26 : can attach an ID and metadata
       * @todo WIP 10/26 🔁 define ⟶ ✔ implement
       */
      void
      verify_Identity()
        {
          Parameter p1 = Parameter::forType<uint>()
                                   .minVal(10)
                                   .build();
          CHECK (10 == p1.getVal<uint>());
          
          // can be copied
          Parameter p2{p1};
          CHECK (10 == p2.getVal<uint>());
          p2.setVal(23.55);
          CHECK (23 == p2.getVal<uint>());
          CHECK (10 == p1.getVal<uint>());
          
          // can be assigned
          p1 = p2;
          CHECK (23 == p2.getVal<uint>());
          // both share the same scale, but operate independently
          p2.setVal(-55);
          CHECK (10 == p2.getVal<uint>());
          CHECK (23 == p1.getVal<uint>());
        }
      
      
      /** @test each parameter has an opaque yet distinct dynamic type.
       *      - types are converted, limited and conformed
       *        automatically, both on setting and getting values
       *      - based on the embedded type information, it is possible
       *        to transfer the value to a differently typed parameter.
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_ParamType()
        {
          Parameter p1 = Parameter::forType<uint>()
                                   .maxVal(10)
                                   .build();
          Parameter p2 = Parameter::forType<float>()
                                   .maxVal(23)
                                   .build();
          p1.setVal(5.5);
          p2.setVal(5.5);
          CHECK (5   == p1.getVal<float>());
          CHECK (5.5 == p2.getVal<float>());
          
          // the par::Provision interface exposes an opaque
          // run-time type info that can be checked for equivalence
          auto type = [](Provision const& p){ return p.getType(); };
          CHECK (not type(p1).matches(type(p2)));
          
          // p3 is created from p2 as prototype....
          Parameter p3 = Parameter::from<float>(p2)
                                   .withValue(55)
                                   .build();
          // p4 is with same base-type (float) but different scale
          Parameter p4 = Parameter::forValue(55.0f)
                                   .build();
          CHECK (5.5 == p2.getVal<float>());         // p2 not changed by use as prototype
          CHECK (23. == p3.getVal<float>());         // p3 inherited the scale -> maxVal applied
          CHECK (55. == p4.getVal<float>());         // p4 has a default (unlimited) scale
          
          CHECK (    type(p2).matches(type(p3)));
          CHECK (not type(p3).matches(type(p4)));
          
          // for known base-type, the scale information can be extracted
          Scale<uint>  s1 = type(p1).getScale<uint>();
          Scale<float> s2 = type(p2).getScale<float>();
          Scale<float> s4 = type(p4).getScale<float>();
          
          CHECK (10 == *s1.maxVal);
          CHECK (23 == *s2.maxVal);
          CHECK (not s4.maxVal);
          
          // note implementation detail: equivalent types share the scale
          CHECK (isSameObject (type(p2).getScale<float>(), type(p3).getScale<float>()));
          
          
          // direct assignment is only allowed when internal types match
          CHECK (p3.getVal<float>() != p2.getVal<float>());
          p3 = p2;
          CHECK (p3.getVal<float>() == p2.getVal<float>());
          
          VERIFY_FAIL ("assignment prohibited for incompatible type"
                      , p1 = p2 );
          
          // However — based on the type and scale information,
          // a value can be transfered between opaque parameters
          // (yet this might adapt or truncate the value)
          p2.setVal(15.5);
          p1.assignValueFrom(p2);
          CHECK (10   == p1.getVal<uint>());
          CHECK (15.5 == p2.getVal<float>());
          
          Parameter pb = Parameter::forValue(true).build();
          CHECK ( 1.0 == pb.getVal<double>());
          
          p2.setVal(0.2);
          pb.assignValueFrom(p2);
          CHECK ( 0.0 == pb.getVal<double>());
          pb.assignValueFrom(p1);
          CHECK (true == pb.getVal<bool>());
        }
      
      
      /** @test demonstrate basics of parameter automation
       *      - based on functions of time
       *      - wrap these into a ParamSource, with type adaptor
       *      - can connect a parameter to a ParamSource
       *      - can then both read the _value_ and _pull_ the parameter
       *      - the value acts as base origin and automation is applied on top
       *      - can connect to any par::Provision -- thus also to another Parameter
       *      - each Parameter in the chain adds its own value
       *      - can disconnect and rewire dynamically
       *      - can only connect to a compatible source
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_Automation()
        {                            // this is a hack for the test, do not handle Time this way! 
          auto fun = [](Time t){ return double(_raw(t)) / Time::SCALE; };
          
          Parameter p1 = Parameter::forValue(5).build();
          CHECK (5 == p1.getVal<int>());
          
          // create a ParamSource from the function
          auto src = wrapSource(fun).forType<int>();
          
          // can connect the Parameter to the ParamSource
          CHECK (p1.connect(src));
          CHECK (5 == p1.getVal<int>());
          CHECK (6 == p1.pullAt<int>(Time{FSecs(1)}));
          CHECK (7 == p1.pullAt<int>(Time{FSecs(2)}));
          p1.setVal(-1);
          CHECK (-1 == p1.getVal<int>());
          CHECK ( 2 == p1.pullAt<int>(Time{FSecs(3)}));
          
          // can connect several parameters
          Parameter p2{p1};
          p2.connect(p1);
          CHECK (-1 == p2.getVal<int>());
          CHECK ( 1 == p2.pullAt<int>(Time{FSecs(3)}));
          p1.setVal(8);
          CHECK (11 == p1.pullAt<int>(Time{FSecs(3)}));
          CHECK (10 == p2.pullAt<int>(Time{FSecs(3)}));        // fun(3) + (val p1: 8) + (val p2: -1)
          p1.disconnect();
          CHECK ( 8 == p1.pullAt<int>(Time{FSecs(3)}));
          CHECK ( 7 == p2.pullAt<int>(Time{FSecs(3)}));        // ⟘     + (val p1: 8) + (val p2: -1)
          
          // can only connect to completely compatible sources
          auto src_double = wrapSource(fun);
          Parameter p3 = Parameter::from<double>(p1).build();
          CHECK (not p1.connect(src_double));
          CHECK (not p1.connect(p3));
          CHECK (not p3.connect(p1));
          CHECK (    p3.connect(src_double));
          CHECK (8.0 == p3.getVal<double>());
          CHECK (5.0 == p3.pullAt<double>(Time{FSecs(-3)}));
          CHECK (7.5 == p3.pullAt<double>(Time{FSecs(-1,2)}));
          CHECK (7   == p3.pullAt<uint>  (Time{FSecs(-1,2)}));
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (Parameter_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
