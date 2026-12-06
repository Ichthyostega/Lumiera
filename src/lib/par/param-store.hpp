/*
  PARAM-STORE.hpp  -  storage container to hold parameters and data sources

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file param-store.hpp
 ** Storage setup and access front-end for parameters in the Render Node model.
 ** @see ParamStore_test
 ** 
 ** @todo WIP-WIP 2026-12 integration of parameters into the Render Node invocation
 */


#ifndef LIB_PAR_PARAM_STORE_H
#define LIB_PAR_PARAM_STORE_H


#include "lib/error.hpp"
#include "lib/par/parameter.hpp"
//#include "lib/meta/variadic-helper.hpp"
#include "lib/allocator-handle.hpp"
#include "lib/linked-elements.hpp"
#include "lib/format-string.hpp"
#include "lib/nocopy.hpp"
//#include "lib/util.hpp"

#include <string_view>
#include <utility>
#include <memory>
#include <map>

namespace lib {
namespace par {
  namespace err = lumiera::error;
  
//  using std::string;
  using util::_Fmt;
  using util::unConst;
  using std::move;
  using StrView = std::string_view;
  
  
  /**
   * Generic helper: manage a stash of objects.
   * Built as adaptor over a STL compliant custom allocator,
   * used to delegate allocations and deallocations. All objects
   * emplaced into this stash will be deallocated once it is discarded.
   * @tparam ALO a template that is compatible with STL allocation_traits.
   * @remark While built to fulfil a special requirement, it was split out
   *   to improve clarity of the code. The functionality is similar (and inspired)
   *   by lib::DelStash, yet this component here is also an allocator and needs
   *   to support integration with custom memory management, which does not
   *   fit well with the requirements for DelStash (by the Advice system)
   * @see ParamStore_test::verify_customAllocation()
   * @see del-stash-test.hpp
   * @see advice.cpp
   */
  template<template<typename> class ALO>
  class StashManager
    : protected allo::StdFactory<ALO<std::byte>>
    {
      using Factory = allo::StdFactory<ALO<std::byte>>;
      
      /** helper to register objects for destruction
       * @remark used with the intrusive LinkedElements,
       *         thus the kill-order is reversed  */
      struct Killer
        {
          using KillFun = void(void*, Factory*);
          
          void* target;
          KillFun* job;
          Killer* next;
          
          template<typename X>
          Killer (X& victim)
            : target{&victim}
            , job{killInstruction<X>()}
            , next{nullptr}
            { }
          
          template<typename X>
          KillFun*
          killInstruction()
            {
              return [](void* target, Factory* fac)
                      {
                        REQUIRE (target);
                        X* victim = static_cast<X*> (target);
                        fac->template dispose (victim);
                      };
            }
        };
      using KillList = LinkedElements<Killer>;
      
      KillList toKill_{};
      
    public:
      using Factory::Factory;
      
     ~StashManager()
        {
          for (auto& kill : toKill_)
            (*kill.job) (kill.target, this);
        }
      
      /**
       * Create and attach an arbitrary object, that will stay alive and
       * at the allocated memory location until this container is destroyed.
       * @return reference to the emplaced instance
       */
      template<typename TY, typename...INIT>
      TY&
      emplace (INIT&& ...initArgs)
        {
          TY& obj = * Factory::template create<TY> (std::forward<INIT> (initArgs)...);
          toKill_.emplace (obj);
          return obj;
        }
      
      /** convenience: rebind the underlying STL allocator if possible */
      template<typename X>
      auto
      adaptAllocator()
        {
          return Factory::template adaptAllocator<X>();
        }
    };
  
  
  
  /**
   * A container to manage a set of Parameters.
   * @note const-ness relates to the set of entries, yet even a
   *       const ParamStore exposes the managed Parameters as mutable.
   */
  template<template<typename> class ALO>
  class ParameterStorage
    : util::NonCopyable
    {
      
      // Setup for a Map backed by a custom allocator...
      using AssocPair  = std::pair<const std::string, Parameter>;
      using Comparator = std::less<std::string>;
      using AssocAlloc = ALO<AssocPair>;
      
      using NamedParameters = std::map<std::string, Parameter, Comparator, AssocAlloc>;
      using SourceStash = StashManager<ALO>;
      
      SourceStash sourceStash_;
      NamedParameters paramMap_;
      
    public:
      class ParMap;
      
      ParameterStorage() = default;
      
      template<class ALX>
      ParameterStorage (ALX&& someBaseAllocator)
        : sourceStash_{std::forward<ALX> (someBaseAllocator)}
        , paramMap_{sourceStash_.template adaptAllocator<Parameter>()}
        { }
      
      
      bool
      empty()  const
        {
          return paramMap_.empty();
        }
      
      bool
      contains (StrView key)  const
        {
          return util::contains (paramMap_, std::string(key));
        }
      
      Parameter&
      get (StrView key)  const
        {
          auto it = paramMap_.find (std::string(key));
          if (it == paramMap_.end())
            throw err::Invalid{_Fmt{"unknown entry \"%s\" requested."} % key};
          else
            return unConst (it->second);
        }
      
      /**
       * Attach a new Parameter object, designated by a symbolic ID.
       * The Parameter is placed into storage obtained by the backing allocator,
       * resides at a stable memory location and is managed by this container.
       */
      Parameter&
      emplace (StrView key, Parameter&& newParam)
        {
          auto [it,isNew] = paramMap_.try_emplace (std::string(key), move(newParam));
          if (not isNew)
            throw err::Logic{_Fmt{"emplace rejected: key \"%s\" already in use."} % key};
          else
            return it->second;
        }
      
      /**
       * Create and attach an arbitrary object, that will stay alive and
       * at a stable memory location until this container is destroyed.
       * @return reference to the emplaced instance
       * @note be sure to store the return value, since it is the only way
       *       to reach the new object, which otherwise is not designated
       *       by any key or index.
       */
      template<typename SRC>
      auto&
      emplace (SRC&& toEmbed)
        {
          using Element = std::decay_t<SRC>;
          return sourceStash_.template emplace<Element> (std::move(toEmbed));
        }
    };
  
  
  /**
   * Accessor handle linked to a ParamStore.
   */
  template<template<typename> class ALO>
  class ParameterStorage<ALO>::ParMap
    : util::NonAssign
    {
      ParameterStorage const& store_;
      
    public:
      ParMap (ParameterStorage const& store)
        : store_{store}
        { }
      // standard copy but no assignment
      
      bool
      empty()  const
        {
          return store_.empty();
        }
      
      Parameter&
      operator[] (StrView key)  const
        {
          return store_.get (key);
        }
    };
  
  
  /** shorthand type name for common use case */
  using ParamStore = ParameterStorage<std::allocator>;
  using ParMap = ParamStore::ParMap;
  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAM_STORE_H*/
