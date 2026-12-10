#pragma once
// Ігрові платформи. Ключі (toKey) збігаються з назвами enum у C#-версії,
// тому обидві програми читають/пишуть один і той самий games.json.
#include <string>
#include <vector>

enum class Platform { PC, PlayStation, Xbox, NintendoSwitch, Mobile, Other };

namespace platforms {

const std::vector<Platform>& all();
std::string toKey(Platform p);          // "NintendoSwitch" — для файлу
std::string displayName(Platform p);    // "Nintendo Switch" — для людини
Platform fromKey(const std::string& key); // кидає std::invalid_argument

} // namespace platforms
