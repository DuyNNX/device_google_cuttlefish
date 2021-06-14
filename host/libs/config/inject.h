/*
 * Copyright (C) 2017 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <fruit/fruit.h>
#include <type_traits>

namespace cuttlefish {

template <typename Deps>
struct Multibindings {
  template <typename Base, typename Impl,
            std::enable_if_t<std::is_base_of<Base, Impl>::value, bool> = true>
  static fruit::Component<Deps> OneBaseOneImpl() {
    return fruit::createComponent().addMultibinding<Base, Impl>();
  }
  template <typename Base, typename Impl,
            std::enable_if_t<!std::is_base_of<Base, Impl>::value, bool> = true>
  static fruit::Component<Deps> OneBaseOneImpl() {
    return fruit::createComponent();
  }

  template <typename Base>
  struct OneBase {
    template <typename... Impls>
    static fruit::Component<Deps> Fn() {
      return fruit::createComponent().installComponentFunctions(
          fruit::componentFunction(OneBaseOneImpl<Base, Impls>)...);
    }
  };

  template <typename... Bases>
  struct Common {
    template <typename... Impls>
    static fruit::Component<Deps> Fn() {
      return fruit::createComponent().installComponentFunctions(
          fruit::componentFunction(OneBase<Bases>::template Fn<Impls...>)...);
    }
  };
};

}  // namespace cuttlefish
