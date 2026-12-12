#include "fh3mod.h"
#include "version.h"

#include <windows.h>
#include <cstddef>
#include <cstring>
#include <initializer_list>

namespace {
constexpr char kInventoryFilter[] =
    " AND NOT IsBarnFind AND NOT IsMidnightCar AND NotAvailableInAutoshow=0"
    " AND IsCarVisible(Garage.ModelId) AND Tires.IsStock=1)";
constexpr char kInventoryReplacement[] =
    " AND ((NOT IsBarnFind AND NotAvailableInAutoshow=0)"
    " OR Garage.Id IN (SELECT CarId FROM BarnfindCars))"
    " AND NOT IsMidnightCar AND IsCarVisible(Garage.ModelId) AND Tires.IsStock=1)";

constexpr char kSelectionFilter[] = "Garage.NotAvailableInAutoshow=0";
constexpr char kSelectionReplacement[] =
    "(Garage.NotAvailableInAutoshow=0 OR Garage.Id IN (SELECT CarId FROM BarnfindCars))";

constexpr char kAvailabilityQuery[] = "SELECT NotAvailableInAutoshow FROM Data_Car WHERE Id=@ordinal";
constexpr char kAvailabilityReplacement[] =
    "SELECT CASE WHEN Id IN (SELECT CarId FROM BarnfindCars) THEN 0"
    " ELSE NotAvailableInAutoshow END AS NotAvailableInAutoshow FROM Data_Car WHERE Id=@ordinal";

using Append = void* (*)(void*, const char*);
constexpr unsigned char kInventoryCall[] = {0xE8, 0xAA, 0x3B, 0x02, 0xFF};
constexpr unsigned char kSelectionSite[] = {0x4C, 0x89, 0x44, 0x24, 0x20};
constexpr unsigned char kAvailabilitySite[] = {0x48, 0x8D, 0x4C, 0x24, 0x20};

struct QuerySite {
    std::size_t instruction;
    std::size_t originalSql;
    const unsigned char* expected;
    uint64_t FH3Context::*argument;
    const char* stock;
    const char* replacement;
    const char* name;
};

constexpr QuerySite kSelection{
    0x1525ABE, 0x2F264F8, kSelectionSite, &FH3Context::r9,
    kSelectionFilter, kSelectionReplacement, "Autoshow selection filter",
};
constexpr QuerySite kAvailability{
    0x112EDCE, 0x2E977F8, kAvailabilitySite, &FH3Context::rdx,
    kAvailabilityQuery, kAvailabilityReplacement, "Autoshow car availability lookup",
};

FH3Mod* mod;
const FH3ModApi* api;
Append originalAppend;
const char* inventoryFilter;
volatile LONG inventoryUsed;

void* AppendInventoryFilter(void* sql, const char* filter) {
    if (filter == inventoryFilter && !api->playing_online()) {
        filter = kInventoryReplacement;
        if (InterlockedCompareExchange(&inventoryUsed, 1, 0) == 0)
            api->log(mod, "Barn Find exception applied to Autoshow inventory");
    }
    return originalAppend(sql, filter);
}

void OverrideQueryArgument(FH3Context* context, void* user) {
    const auto& site = *static_cast<const QuerySite*>(user);
    auto& argument = context->*(site.argument);
    const auto* sql = reinterpret_cast<const char*>(argument);
    if (sql && !api->playing_online() && std::strcmp(sql, site.stock) == 0)
        argument = reinterpret_cast<uint64_t>(site.replacement);
}

DWORD WINAPI Install(LPVOID) {
    auto* base = static_cast<unsigned char*>(api->wait_for_code(INFINITE));
    if (!base)
        return 0;

    inventoryFilter = reinterpret_cast<const char*>(base + 0x2ECC280);
    if (std::memcmp(base + 0x12B9F61, kInventoryCall, sizeof kInventoryCall) != 0 ||
        std::memcmp(inventoryFilter, kInventoryFilter, sizeof kInventoryFilter) != 0) {
        api->log(mod, "Autoshow inventory does not match the supported FH3 executable");
        return 0;
    }

    for (const QuerySite* site : {&kSelection, &kAvailability}) {
        if (std::memcmp(base + site->instruction, site->expected, 5) != 0 ||
            std::strcmp(reinterpret_cast<const char*>(base + site->originalSql), site->stock) != 0) {
            api->log(mod, "Autoshow availability does not match the supported FH3 executable");
            return 0;
        }
    }

    auto* inventory = api->hook_call(mod, "Autoshow inventory filter", base + 0x12B9F61,
                                     reinterpret_cast<void*>(&AppendInventoryFilter),
                                     reinterpret_cast<void**>(&originalAppend));
    auto* selection = api->hook_instruction(mod, kSelection.name, base + kSelection.instruction,
                                            OverrideQueryArgument, const_cast<QuerySite*>(&kSelection));
    auto* availability = api->hook_instruction(mod, kAvailability.name, base + kAvailability.instruction,
                                               OverrideQueryArgument, const_cast<QuerySite*>(&kAvailability));
    if (inventory && selection && availability)
        api->enable_hooks(mod, nullptr);
    else
        api->log(mod, "Could not register all Autoshow query hooks");
    return 0;
}
}

FH3MOD_EXPORT int fh3mod_init(const FH3ModApi* platform) {
    if (platform->api_version < 9)
        return 1;
    api = platform;
    FH3ModInfo info{};
    info.size = sizeof info;
    info.name = "Barn Finds in Autoshow";
    info.version = BARN_FIND_AUTOSHOW_VERSION;
    info.github_repo = "suderek22/FH3_BarnFindAutoshow";
    info.check_updates = 1;
    info.offline_only = 1;
    mod = api->register_mod(&info);
    if (!mod)
        return 1;
    HANDLE worker = CreateThread(nullptr, 0, Install, nullptr, 0, nullptr);
    if (!worker)
        return 1;
    CloseHandle(worker);
    return 0;
}
