//
// Copyright (C) 2022 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <algorithm>
#include <type_traits>
#include <unordered_set>

#include <gtest/gtest.h>

#include "host/commands/cvd/instance_database_types.h"
#include "host/commands/cvd/instance_database_utils.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/unittests/instance_database_test_helper.h"

namespace cuttlefish::instance_db::unittest {
namespace {

bool Match(const LocalInstanceGroup& group,
           const unittest::GroupFields& fields) {
  return (group.GroupName() == fields.group_name) &&
         (group.HomeDir() == fields.home) &&
         (group.HostBinariesDir() == fields.host_binaries_dir);
}

template <typename SearchKey>
std::enable_if_t<true, void> SearchAndTest(const InstanceDatabase& db,
                                           const GroupFields& fields,
                                           const SearchKey& key) {
  // SearchKey is either Query or Queries
  auto result_set = db.FindGroups(key);
  ASSERT_TRUE(result_set.ok());
  ASSERT_EQ((*result_set).size(), 1);

  auto result_single = db.FindGroup(key);
  ASSERT_TRUE(result_single.ok());
  auto group = *result_single;
  ASSERT_TRUE(cuttlefish::instance_db::unittest::Match(group, fields));
}

}  // namespace
}  // namespace cuttlefish::instance_db::unittest

TEST(CvdInstanceDatabaseTest, EmptyAddClear) {
  using Tester = cuttlefish::instance_db::unittest::DbTester;
  auto tester = Tester();
  auto& db = tester.Db();
  ASSERT_TRUE(db.IsEmpty());
  ASSERT_TRUE(db.InstanceGroups().empty());
  const auto& group_fields_list = tester.GroupFieldsList();
  for (const auto& [group_name, home, host_bin_dir] : group_fields_list) {
    auto result = db.AddInstanceGroup(group_name, home, host_bin_dir);
    ASSERT_TRUE(result.ok());
    ASSERT_FALSE(db.IsEmpty());
  }

  ASSERT_FALSE(db.InstanceGroups().empty());
  db.Clear();
  ASSERT_TRUE(db.IsEmpty());
  ASSERT_TRUE(db.InstanceGroups().empty());
}

TEST(CvdInstanceDatabaseTest, EmptyInstanceGroups) {
  using Tester = cuttlefish::instance_db::unittest::DbTester;
  auto tester = Tester();
  auto& db = tester.Db();
  const auto& group_fields_list = tester.GroupFieldsList();
  for (const auto& [group_name, home, host_bin_dir] : group_fields_list) {
    auto result = db.AddInstanceGroup(group_name, home, host_bin_dir);
    ASSERT_TRUE(result.ok());
  }

  // single query search
  for (const auto& fields : group_fields_list) {
    using Query = cuttlefish::instance_db::Query;
    using cuttlefish::instance_db::unittest::SearchAndTest;
    SearchAndTest<Query>(db, fields,
                         {cuttlefish::selector::kHomeField, fields.home});
    SearchAndTest<Query>(
        db, fields, {cuttlefish::selector::kGroupNameField, fields.group_name});
  }

  // multi-queries search
  for (const auto& fields : group_fields_list) {
    using Queries = cuttlefish::instance_db::Queries;
    Queries queries{{cuttlefish::selector::kHomeField, fields.home},
                    {cuttlefish::selector::kGroupNameField, fields.group_name}};
    using cuttlefish::instance_db::unittest::SearchAndTest;
    SearchAndTest<Queries>(db, fields, queries);
  }
}

TEST(CvdInstanceDatabaseTest, EmptyInstanceGroupsRemoveTest) {
  using Tester = cuttlefish::instance_db::unittest::DbTester;
  auto tester = Tester();
  auto& db = tester.Db();
  const auto& group_fields_list = tester.GroupFieldsList();
  for (const auto& [group_name, home, host_bin_dir] : group_fields_list) {
    auto result = db.AddInstanceGroup(group_name, home, host_bin_dir);
    ASSERT_TRUE(result.ok());
  }

  // add, multi-queries search, remove, and search to confirm
  for (const auto& fields : group_fields_list) {
    using Queries = cuttlefish::instance_db::Queries;
    Queries queries{{cuttlefish::selector::kHomeField, fields.home},
                    {cuttlefish::selector::kGroupNameField, fields.group_name}};
    auto result = db.FindGroup(queries);
    ASSERT_TRUE(result.ok());
    const auto group = *result;
    db.RemoveInstanceGroup(group);
    auto test_after_removal =
        [&db](const cuttlefish::instance_db::Query& query) {
          auto result = db.FindGroups(query);
          ASSERT_TRUE(result.ok() && (*result).empty());
          // this is not ok if there is not exactly one group found:
          ASSERT_FALSE(db.FindGroup(query).ok());
        };
    test_after_removal({cuttlefish::selector::kHomeField, fields.home});
    test_after_removal(
        {cuttlefish::selector::kGroupNameField, fields.group_name});
  }
}

/**
 * returns a vector of vector where i th vector is a set of per-instance names
 * for i th group
 *
 */
static std::vector<std::vector<std::string>> GenerateInstanceNamesForGroups(
    const int n_groups) {
  std::vector<std::vector<std::string>> names_2d_table;
  for (int i = 0; i < n_groups; i++) {
    std::unordered_set<std::string> per_group_names;
    // It does not have to be so but let's generate i+1 instance names for i th
    // group
    for (int j = 0; j < i + 1; j++) {
      std::string name;
      do {
        name = cuttlefish::instance_db::unittest::GetRandomInstanceNameToken(5);
      } while (per_group_names.find(name) != per_group_names.end());
      per_group_names.insert(name);
    }
    names_2d_table.emplace_back(std::vector<std::string>{
        per_group_names.cbegin(), per_group_names.cend()});
  }
  return names_2d_table;
}

TEST(CvdInstanceDatabaseTest, InstanceAddAndFind) {
  using Tester = cuttlefish::instance_db::unittest::DbTester;
  auto tester = Tester();
  auto& db = tester.Db();
  const auto& group_fields_list = tester.GroupFieldsList();
  const auto n_groups = std::min<unsigned>(5, tester.kNGroups);
  for (int i = 0; i < n_groups; i++) {
    const auto& [group_name, home, host_bin_dir] = group_fields_list[i];
    ASSERT_TRUE(db.AddInstanceGroup(group_name, home, host_bin_dir).ok());
  }

  auto testing_instance_names = GenerateInstanceNamesForGroups(n_groups);
  /*
   * now, we have something like:
   *  testing_instance_names = {{"abc"}, {"def", "efg"}}
   *  if n_groups was 2
   */
  auto&& instance_groups = db.InstanceGroups();
  ASSERT_TRUE(testing_instance_names.size() == n_groups &&
              instance_groups.size() == n_groups);

  unsigned instance_id = 0;
  // add testing_instance_names[g] to instance_groups[g]
  for (int g = 0; g < n_groups; g++) {
    std::vector<std::string> name_set{testing_instance_names[g].begin(),
                                      testing_instance_names[g].end()};

    for (int i = 0; i < name_set.size(); i++) {
      instance_id++;  // starting from 1
      auto r = db.AddInstance(instance_groups[g], instance_id, name_set[i]);
      ASSERT_TRUE(r.ok());
      // try very big number, and fail
      auto r2 =
          db.AddInstance(instance_groups[g], instance_id + 1000, name_set[i]);
      ASSERT_FALSE(r2.ok());
      // try an instance name that doesn't exist
      // note that Tester makes id + 6 long names internally
      auto r3 = db.AddInstance(instance_groups[g], instance_id,
                               name_set[i] + "should_never_found_name");
      ASSERT_FALSE(r3.ok());
    }
  }

  // check each group
  for (int g = 0; g < n_groups; g++) {
    auto&& instances = instance_groups[g].Instances();
    ASSERT_TRUE(testing_instance_names[g].size() == instances.size());
    std::unordered_set<std::string> names{testing_instance_names[g].begin(),
                                          testing_instance_names[g].end()};
    for (const auto& instance : instances) {
      ASSERT_TRUE(names.find(instance.PerInstanceName()) != names.end());
    }
  }

  // FindById
  for (unsigned j = 1; j <= instance_id; j++) {
    using namespace cuttlefish::selector;
    auto r = db.FindInstance({kInstanceIdField, std::to_string(j)});
    ASSERT_TRUE(r.ok());
    auto& instance = *r;
    ASSERT_TRUE(instance.InstanceId() == j);
    // j + 100 is intended to be a "too big to be found" number
    auto r2 = db.FindInstance({kInstanceIdField, std::to_string(j + 100)});
    ASSERT_FALSE(r2.ok());
  }

  // FindByNames
  for (const auto& names : testing_instance_names) {
    for (const auto& name : names) {
      using namespace cuttlefish::selector;
      auto r = db.FindInstance({kInstanceNameField, name});
      ASSERT_TRUE(r.ok());
      ASSERT_EQ(name, (*r).PerInstanceName());
    }
  }

  // Testing some invalid instance names
  {
    using namespace cuttlefish::selector;
    ASSERT_FALSE(db.FindInstance({kInstanceNameField, ""}).ok());
    ASSERT_FALSE(db.FindInstance({kInstanceNameField, "never-exists"}).ok());
  }
}
