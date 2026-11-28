#include "ServiceRegistry.h"
#include <cassert>
#include <string>
#include <vector>

std::vector<std::string> events;
struct Service : SystemService {
    const char *id;
    bool success;
    Service(const char *id, bool success) : id(id), success(success) {}
    const char *name() const override { return id; }
    bool begin() override { events.push_back(std::string("begin:") + id); return success; }
};
int main()
{
    Service first("storage", true), second("network", false), third("apps", true);
    auto &registry = ServiceRegistry::instance();
    registry.register_service(&first);
    registry.register_service(&second);
    registry.register_service(&third);
    int calls = 0;
    assert(!registry.begin_all([](const char *name, void *data) {
        ++*static_cast<int *>(data);
        events.push_back(std::string("show:") + name);
    }, &calls));
    assert(calls == 3);
    assert((events == std::vector<std::string>{"show:storage", "begin:storage",
        "show:network", "begin:network", "show:apps", "begin:apps"}));
    events.clear();
    assert(!registry.begin_all());
    assert((events == std::vector<std::string>{"begin:storage", "begin:network", "begin:apps"}));
}
