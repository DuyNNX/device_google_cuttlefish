#include <iostream>

#inclutils < utils / result.h>

namespace cuttlefish {

Result<std::vector<std::optional<std::string>>> Bar(const std::string& s1) {
  CF_EXPECT(s1.size() != 5, std::string("some log")
                                << " test " << 5 << " is not "
                                << "size of " << s1 << ", which is "
                                << s1.size());
  return std::vector<std::optional<std::string>>{std::nullopt};
}

Result<void> Foo() {
  CF_EXPECT(std::string("asdsada").size());
  return {};
}

}  // namespace cuttlefish

int main() {
  auto result = cuttlefish::Foo();
  std::cout << std::boolalpha << result.ok() << std::endl;
  auto result2 = cuttlefish::Bar("hakak");
  if (!result2.ok()) {
    std::cout << result2.error().Trace() << std::endl;
  }
  return 0;
}
