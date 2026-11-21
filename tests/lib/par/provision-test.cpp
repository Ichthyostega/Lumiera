/*
  Provision(Test)  -  verify parameter value provision and automation

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file provision-test.cpp
 ** unit test \ref Provision_test
 */


#include "test/run.hpp"
#include "test/test-helper.hpp"
#include "lib/par/provision.hpp"
#include "lib/par/param-source.hpp"
#include "lib/util.hpp"

#include <string>

using std::string;
using lib::time::Time;
using lib::time::FSecs;


namespace lib {
namespace par {
namespace test{
  
  
  
  
  
  
  /**************************************************************************//**
   * @test document behaviour of parameter value provision and automation function.
   *     - demonstrate the value getter and setter functionality
   *     - explore what can be done with the run-time type of a Provision
   *     - explain the function evaluation and overlay "joining"
   */
  class Provision_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          verify_Value();
          verify_TypeID();
          verify_Function();
        }
      
      
      /** @test value handling through the Provision interface
       *      - the API works in terms of a value buffer
       *      - value buffers imply forced casts and unchecked access
       *      - the Provision API allows to get and set "the value"
       *      - and all these accesses are implicitly typed to an
       *        non-disclosed, opaque internal type that must be
       *        used consistently (the user's responsibility!)
       *      - the _setter functionality_ is optional
       */
      void
      verify_Value()
        {
          // manipulate through ValBuff references
          int value{0};
          ValBuff& buff = asValBuff(value);
          asValue<int>(buff) = 23;
          CHECK (23 == value);
          
          // Warning! these are force-casts and can write out-of-bounds
          ValBuffStorage<8> largeBuff;
          asValue<uint64_t>(largeBuff) = 0x5'0000'0000;
          ValBuff& lbuff{largeBuff};
          CHECK (INT_MAX  < asValue<int64_t>(lbuff));
          CHECK (      0 == asValue<uint>(lbuff));
          asValue<char>(lbuff) = '*';  // life and universe and everything
          CHECK (asValue<uint64_t>(largeBuff) == 0x5'0000'002A);
          
          Parameter p = Parameter::forValue(5).build();
          Provision& pv{p};
          CHECK (23 == value);
          pv.extractInto (buff);
          CHECK ( 5 == value);
          
          CHECK (pv.canAdapt());
          pv.setValFrom(lbuff);           // note: unchecked access with the internal type of the Parameter
          CHECK (42 == p.getVal<int>()); //        in this case, it was accessed asValue<int>() because p1 holds int values
          
          // not every Provision allows to set values
          FullDomain<double> ddom;
          Provision& vs{ddom};
          CHECK (not vs.canAdapt());
          VERIFY_FAIL ("Parameter not adjustable"
                      , vs.setValFrom(lbuff)   );
        }
      
      
      /** @test opaque type-ID and Scale access
       *      - every Provision exposes an opaque TypeID
       *      - this allows to check for matching run-time type
       *      - the BaseType (full domain) is distinguished from a Scale type
       *      - access the Scale from a TypeID, for a known value type
       *      - Scales are managed in a per-type static registry
       *      - access by ID is guarded by the value type (compile time)
       *      - can build a TypeID from a scale ID and use this as _Prototype_
       *        to create further parameters, possibly with type conversion.
       *      - a functor-trampoline can be used to dispatch into a typed context.
       */
      void
      verify_TypeID()
        {
          FullDomain<float> fdom;
          Parameter p = Parameter::forType<float>().minVal(5).build();
          
          Provision& pd{fdom};
          Provision& pp{p};
          Provision::TypeID td = pd.getType();
          Provision::TypeID tp = pp.getType();
          
          CHECK (sizeof(td) < sizeof(int64_t));
          CHECK (td.matches<float>());
          CHECK (tp.matches<float>());
          CHECK (not td.matches(tp));
          CHECK (not tp.matches(td));
          CHECK (not tp.matches<int>());
          CHECK (not td.matches<int>());
          
          Provision::TypeID tb{BaseTypeID<float>()};
          CHECK (not tb.matches(tp));
          CHECK (    tb.matches(td));
          
          // can access the registered Scale from a TypeID
          Scale<float> const& sp = tp.getScale<float>();
          CHECK (sp.isValid());
          CHECK (not sp.empty());
          CHECK (5.0f == *sp.minVal);
          CHECK (LIN  == sp.metric);
          
          Scale<float> const& sb = tb.getScale<float>();
          CHECK (sb.isValid());
          CHECK (    sb.empty());
          CHECK (not sb.minVal);
          CHECK (LIN  == sp.metric);
          
          VERIFY_FAIL ("contradiction to the underlying parameter type"
                      , tb.getScale<int>() );
          
          // Scales are maintained in a per-type static registry
          ScaleRegistry::ID<float> spID = tp.getScaleID<float>();
          CHECK (0 != spID);
          CHECK (0 == td.getScaleID<float>());
          Scale<float> const& sx = ScaleRegistry::getScale(spID);
          CHECK (    util::isSameObject (sx, sp));
          CHECK (not util::isSameObject (sx, sb));
          
          
          // define and register a scale and use this as »prototype«
          Scale<int> scaleMax = {.maxVal=3};
          ScaleRegistry::ID<int> smID = ScaleRegistry::registerScale (scaleMax);
          Provision::TypeID protoMax{smID};
          CHECK (protoMax.matches<int>());
          
          Parameter pm = Parameter::forType<double>(protoMax).build();  // note: type conversion from int to double
          CHECK (0.0 == pm.getVal<double>());
          CHECK (5.f == p.getVal<float>());
          pm.assignValueFrom(p);
          CHECK (3.0 == pm.getVal<double>());    // has been conformed to the maxVal
          pm.setVal(1);
          CHECK (1.0 == pm.getVal<double>());
          pm.setVal(10);
          CHECK (3.0 == pm.getVal<double>());
          
          
          // dispatch to a generic functor that accepts a scale
          auto funny = []<par_basetype TY>(Scale<TY> const& scale){ return string{scale}; };
          CHECK (funny(scaleMax) == "Scale<int>{LIN| maxVal:3}"_expect );
          CHECK (funny(sp)     == "Scale<float>{LIN| minVal:5}"_expect );
          CHECK (funny(sb)     == "Scale<float>{LIN| ∅ }"_expect );
          
          using Funny = decltype(funny);
          // using this functor, the dispatch can be invoked from the run-time-type alone...
          CHECK (protoMax.dispatchScale<Funny>() == "Scale<int>{LIN| maxVal:3}"_expect);
          CHECK (tp.dispatchScale<Funny>()     == "Scale<float>{LIN| minVal:5}"_expect);
          CHECK (td.dispatchScale<Funny>()     == "Scale<float>{LIN| ∅ }"_expect      );
        }
      
      
      /** @test invoke an _overlay Provision_ as function of time (≙ parameter automation)
       *      - define a simple function of time (actually this is a hack;
       *        you should not "break" into the internal representation of an
       *        Time value, rather it should be quantised into a time grid)
       *      - package that function as a ParamSource, implementing the Provision interface
       *      - furthermore, use a int parameter, and verify its value can be accessed
       *      - the Provision::joinAt() API _evaluates_ and _joins_ the result
       *        as an "overlay" on top of a given value. Demonstrate this with
       *        various time values. Note that a ParamSource can include a conversion.
       *      - then _connect_ the source to the parameter
       *      - can pull/evaluate the chain of parameter and source
       *      - but can only connect to a source with compatible type
       */
      void
      verify_Function()
        {                            // this is a hack for the test, do not handle Time this way!
          auto fun = [](Time t){ return double(_raw(t)) / Time::SCALE; };
          Parameter p = Parameter::forValue(5).build();
          Time time0{FSecs(0)};
          Time time2{FSecs(2)};
          Time time9{FSecs(9)};
          CHECK (9 == fun(time9)     );
          CHECK (5 == p.getVal<int>());
          
          // create a ParamSource from the function
          auto src = wrapSource(fun).forType<int>();
          
          Provision& psrc{src};
          Provision& ppar{p};
          
          int value{23};
          int result{0};
          ValBuff& bVal = asValBuff(value);
          ValBuff& bRes = asValBuff(result);
          
          // invoke the source-function and _join_ it as _overlay_ to a value
          psrc.joinAt (time9, bVal, bRes);
          CHECK (23+9 == result);
          value = 55;
          psrc.joinAt (time9, bVal, bRes);
          CHECK (55+9 == result);
          psrc.joinAt (time0, bVal, bRes);
          CHECK (55+0 == result);
          
          // note: a value conversion was configured into the ParamSource
          Time time32{FSecs(3,2)};
          CHECK (1.5 == fun(time32));
          psrc.joinAt (time32, bVal, bRes);
          CHECK (55+1 == result);        // ParamSource evaluated to int(1.5) ≡ 1
          
          // every Provision can be "evaluated" this way,
          // yet might actually not have an function-overlay to evaluate
          ppar.extractInto(bRes);        // what was "joined" was just the param value 5
          CHECK (   5 == result);
          ppar.joinAt (time9, bVal, bRes);
          CHECK (55+5 == result);        // result does not depend on time
          ppar.joinAt (time2, bVal, bRes);
          CHECK (55+5 == result);
          ppar.extractInto(bRes);        // what was "joined" was just the param value 5
          CHECK (   5 == result);
          
          // can connect a *compatible* Provision as overlay
          CHECK (ppar.getType().matches(psrc.getType()));
          CHECK (ppar.connect(psrc));
          
          // the "value getter" still works as before
          ppar.extractInto(bRes);
          CHECK (5 == result);
          psrc.extractInto(bRes);        // this ParamSource actually has no value to get
          CHECK (0 == result);
          
          // but can now pull/evaluate the chain of Parameter and ParamSource
          ppar.joinAt (time9, bVal, bRes);
          CHECK (55+5+9 == result);
          ppar.joinAt (time32, bVal, bRes);
          CHECK (55+5+1 == result);
          
          // the offset values are dynamic
          value = 23;
          ppar.setValFrom(asValBuff(7));
          ppar.extractInto(bRes);
          CHECK (7 == result);
          ppar.joinAt (time2, bVal, bRes);
          CHECK (23+7+2 == result);
          
          // can not connect to an incompatible Provision
          auto src_double = wrapSource(fun);
          CHECK (src_double.getType().matches<double>());
          CHECK (       src.getType().matches<int>());
          
          double res_double{0.0};
          src_double.joinAt (time32, asValBuff(0.25), asValBuff(res_double));
          CHECK (0.25+1.5 == res_double);
          
          // but can not connect that to the int-Parameter
          CHECK (not ppar.connect(src_double));
          
          // the previous connection remained intact
          ppar.joinAt (time2, bVal, bRes);
          CHECK (23+7+2 == result);
          
          ppar.disconnect();
          ppar.joinAt (time2, bVal, bRes);
          CHECK (23+7+0 == result);      // no function-overlay added to the result anymore
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (Provision_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
