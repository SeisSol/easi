#include "easi/Component.h"
#include "easi/Query.h"
#include "easi/ResultAdapter.h"
#include "easi/YAMLParser.h"

#include <memory>

struct Result {
  double value{0};
};

int main() {
  easi::YAMLParser parser(3);
  const std::unique_ptr<easi::Component> model(
      parser.parse(YAML::Load("!ConstantMap\nmap:\n  value: 5\n"), {"x", "y", "z"}));

  easi::Query query(1, 3);
  query.group(0) = 0;
  for (unsigned d = 0; d < 3; ++d) {
    query.x(0, d) = 0;
  }

  Result result;
  easi::ArrayOfStructsAdapter<Result> adapter(&result);
  adapter.addBindingPoint("value", &Result::value);
  model->evaluate(query, adapter);

  return result.value == 5 ? 0 : 1;
}
