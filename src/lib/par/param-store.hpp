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
   * A container to manage a set of Parameters.
   * @note const-ness relates to the set of entries, yet even a
   *       const ParamStore exposes the managed Parameters as mutable.
   */
  template<template<typename> class ALO>
  class ParameterStorage
    : private allo::StdFactory<ALO<std::byte>>
    , util::NonCopyable
    {
      using _Factory = allo::StdFactory<ALO<std::byte>>;
      
      /** helper to register objects for destruction
       * @remark used with the intrusive LinkedElements,
       *         thus the kill-order is reversed  */
      struct Killer
        {
          using KillFun = void(void*, _Factory*);
          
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
              return [](void* target, _Factory* fac)
                      {
                        REQUIRE (target);
                        X* victim = static_cast<X*> (target);
                        fac->template dispose (victim);
                      };
            }
        };
      using SourceKillers = LinkedElements<Killer>;
      
      // Setup for a Map backed by a custom allocator...
      using AssocPair  = std::pair<const std::string, Parameter>;
      using Comparator = std::less<std::string>;
      using AssocAlloc = ALO<AssocPair>;
      
      using NamedParameters = std::map<std::string, Parameter, Comparator, AssocAlloc>;
      
      NamedParameters paramMap_;
      SourceKillers   deleters_;
      
    public:
      class ParMap;
      
      ParameterStorage() = default;
      
      template<class ALX>
      ParameterStorage (ALX&& someBaseAllocator)
        : _Factory{std::forward<ALX> (someBaseAllocator)}
        , paramMap_{_Factory::template adaptAllocator<Parameter>()}
        { }
      
     ~ParameterStorage()
        {
          for (auto& kill : deleters_)
            (*kill.job) (kill.target, this);
        }
      
      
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
      template<typename TY, typename...INIT>
      TY&
      emplace (INIT&& ...initArgs)
        {
          TY& obj = * _Factory::template create<TY> (std::forward<INIT> (initArgs)...);
          deleters_.emplace (obj);
          return obj;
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
