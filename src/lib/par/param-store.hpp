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
 ** The purpose of this managing container is to provide a stable memory location
 ** for a set of parameters, together with any adapters, converters and automation
 ** data sources they are connected to. Optionally, any STL compliant custom allocator
 ** can be used to manage the backing storage. The primary parameters intended for
 ** external use will be registered using a symbolic ID as access key, while the
 ** additional service objects will be just attached and connected initially.
 ** A lightweight [access-handle](\ref lib::par::ParameterStorage::ParamMap)
 ** can be attached to expose the named parameters with map-style access.
 ** 
 ** Generally speaking, Parameters define and control those parts of the Render Node
 ** network that is not fixed and predetermined, but can be manipulated dynamically.
 ** Parameters can be connected to further, parameter-like data sources — which is
 ** how Automation is integrated in Lumiera. The parameters directly connected to
 ** the clips and effects are configured from the Session, and will be translated
 ** by the Builder into a network of control connections that spans the primary
 ** render pipeline. Those parameters are attached per Segment of the Node model
 ** and connected directly through the closure of a parameter-functor that is
 ** defined alongside of the Render Node to be controlled by those parameters.
 ** Further parameters relate to a global scope, and can control aspects of
 ** the playback process; these are passed through the RenderOutputCtx and
 ** can be accessed from the Nodes through the TurnoutSystem established
 ** for each render invocation.
 ** @see ParamStore_test
 ** @see render-invocation.hpp
 */


#ifndef LIB_PAR_PARAM_STORE_H
#define LIB_PAR_PARAM_STORE_H


#include "lib/error.hpp"
#include "lib/par/parameter.hpp"
#include "lib/allocator-handle.hpp"
#include "lib/linked-elements.hpp"
#include "lib/format-string.hpp"
#include "lib/nocopy.hpp"

#include <string_view>
#include <utility>
#include <memory>
#include <map>

namespace lib {
namespace par {
  namespace err = lumiera::error;
  
  using StrView = std::string_view;
  using util::unConst;
  using util::_Fmt;
  using std::move;
  
  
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
          Killer* next;  // intrusive list
          
          void
          execute (Factory* cleaner)
            {
              (*job) (target,cleaner);
            }
          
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
      using Killocator = linked_elements::OwningAllocated<ALO<Killer>>;
      using KillList = LinkedElements<Killer,Killocator>;
      
      KillList toKill_;
      
      
    public:
      StashManager() = default;
      
      template<class ALX>
      StashManager (ALX&& someAllo)
        : Factory{std::forward<ALX> (someAllo)}
        , toKill_{Factory::template adaptAllocator<Killer>()}
        { }
      
     ~StashManager()
        try {
            for (auto& kill : toKill_)
              kill.execute (this);
          }
        ERROR_LOG_AND_IGNORE (engine, "clean-up of parameter-sources")
      
      /**
       * Create and attach an arbitrary object, that will stay alive and fixed
       * at the allocated memory location until this container is destroyed.
       * @return reference to the emplaced instance
       * @note EX_STRONG
       */
      template<typename TY, typename...INIT>
      TY&
      emplace (INIT&& ...initArgs)
        {
          TY& obj = * Factory::template create<TY> (std::forward<INIT> (initArgs)...);
          try {
              toKill_.emplace (obj);
            }
          catch(...)
            {
              Factory::template dispose (&obj);
              throw;
            }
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
   * This storage manager provides two distinct functions
   * - emplace a Parameter record, registered with a symbolic name
   * - emplace some additional service object anonymously
   * Typically some parameters and associated automation sources
   * are configured here, and then a \ref ParameterStorage::ParMap
   * is passed on as handle to access the named parameters.
   * @tparam ALO any STL compliant allocator template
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
      class ParamMap;
      
      ParameterStorage() = default;
      
      template<class ALX>
      ParameterStorage (ALX&& someBaseAllocator)
        : sourceStash_{std::forward<ALX> (someBaseAllocator)}
        , paramMap_{sourceStash_.template adaptAllocator<AssocPair>()}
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
  class ParameterStorage<ALO>::ParamMap
    : util::NonAssign
    {
      ParameterStorage const& store_;
      
    public:
      ParamMap (ParameterStorage const& store)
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
  
  
  /** shorthand type name for common use case (heap-allocated) */
  using ParamStore = ParameterStorage<std::allocator>;
  using ParamMap = ParamStore::ParamMap;
  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAM_STORE_H*/
