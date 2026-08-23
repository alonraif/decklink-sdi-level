// decklink_level.cpp
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "DeckLinkAPI.h"
#include "DeckLinkAPIConfiguration.h"

// ---------- tiny helpers ----------
static std::string safeStr(const char* s) { return s ? std::string(s) : std::string(""); }

static std::string jsonEscape(const std::string& in) {
  std::string out;
  out.reserve(in.size() + 8);
  for (char c : in) {
    switch (c) {
      case '\\': out += "\\\\"; break;
      case '"':  out += "\\\""; break;
      case '\b': out += "\\b";  break;
      case '\f': out += "\\f";  break;
      case '\n': out += "\\n";  break;
      case '\r': out += "\\r";  break;
      case '\t': out += "\\t";  break;
      default:
        // Control characters
        if ((unsigned char)c < 0x20) {
          char buf[7];
          std::snprintf(buf, sizeof(buf), "\\u%04x", (unsigned char)c);
          out += buf;
        } else {
          out += c;
        }
    }
  }
  return out;
}

static IDeckLinkIterator* makeIterator() {
  return CreateDeckLinkIteratorInstance();
}

static void printUsage(const char* exe) {
  std::fprintf(stderr,
    "Usage:\n"
    "  %s list-json\n"
    "  %s toggle-json <index>\n"
    "  %s toggle-all-json\n"
    "  %s set-idle-json <index> <black|lastframe>\n"
    "  %s set-idle-all-json <black|lastframe>\n",
    exe, exe, exe, exe, exe
  );
}

// ---------- core logic ----------
struct ToggleResult {
  bool found = false;
  bool supported = false;
  bool readOk = false;
  bool setOk = false;
  bool verifyOk = false;
  bool currentA = false;
  bool targetA = false;
  bool finalA = false;
  std::string name;
  std::string error;
};

static ToggleResult toggle_one_by_index(int wantedIndex) {
  ToggleResult r;

  IDeckLinkIterator* it = makeIterator();
  if (!it) {
    r.error = "CreateDeckLinkIteratorInstance() failed (is Desktop Video installed?)";
    return r;
  }

  IDeckLink* dl = nullptr;
  int idx = 0;

  while (it->Next(&dl) == S_OK) {
    if (idx == wantedIndex) {
      r.found = true;

      const char* nameC = nullptr;
      dl->GetDisplayName(&nameC);
      r.name = safeStr(nameC);

      IDeckLinkConfiguration* cfg = nullptr;
      if (dl->QueryInterface(IID_IDeckLinkConfiguration, (void**)&cfg) != S_OK || !cfg) {
        r.error = "No IDeckLinkConfiguration interface";
        dl->Release();
        dl = nullptr;
        break;
      }

      r.supported = true;

      bool currentA = false;
      if (cfg->GetFlag(bmdDeckLinkConfigSMPTELevelAOutput, &currentA) != S_OK) {
        r.error = "Cannot read bmdDeckLinkConfigSMPTELevelAOutput";
        cfg->Release();
        dl->Release();
        dl = nullptr;
        break;
      }

      r.readOk = true;
      r.currentA = currentA;
      r.targetA = !currentA;

      if (cfg->SetFlag(bmdDeckLinkConfigSMPTELevelAOutput, r.targetA) != S_OK) {
        r.error = "Failed to set bmdDeckLinkConfigSMPTELevelAOutput";
        cfg->Release();
        dl->Release();
        dl = nullptr;
        break;
      }

      r.setOk = true;

      // Persist if supported (not required, but useful)
      cfg->WriteConfigurationToPreferences();

      bool verifyA = currentA;
      if (cfg->GetFlag(bmdDeckLinkConfigSMPTELevelAOutput, &verifyA) != S_OK) {
        r.error = "Cannot re-read flag for verification";
        cfg->Release();
        dl->Release();
        dl = nullptr;
        break;
      }

      r.finalA = verifyA;
      r.verifyOk = (verifyA == r.targetA);

      cfg->Release();
      dl->Release();
      dl = nullptr;
      break;
    }

    dl->Release();
    dl = nullptr;
    idx++;
  }

  it->Release();

  if (!r.found && r.error.empty())
    r.error = "Index out of range";

  return r;
}

// ---------- end-of-stream (idle) output ----------
static const char* idleModeName(int64_t v) {
  switch ((BMDIdleVideoOutputOperation)v) {
    case bmdIdleVideoOutputBlack:     return "black";
    case bmdIdleVideoOutputLastFrame: return "lastframe";
    default:                          return "unknown";
  }
}

static bool parseIdleMode(const char* s, int64_t* out) {
  if (!s) return false;
  if (std::strcmp(s, "black") == 0)     { *out = bmdIdleVideoOutputBlack;     return true; }
  if (std::strcmp(s, "lastframe") == 0) { *out = bmdIdleVideoOutputLastFrame; return true; }
  return false;
}

struct IdleResult {
  bool found = false;
  bool supported = false;
  bool readOk = false;
  bool setOk = false;
  bool verifyOk = false;
  int64_t currentMode = 0;
  int64_t targetMode = 0;
  int64_t finalMode = 0;
  std::string name;
  std::string error;
};

static IdleResult set_idle_one_by_index(int wantedIndex, int64_t targetMode) {
  IdleResult r;
  r.targetMode = targetMode;

  IDeckLinkIterator* it = makeIterator();
  if (!it) {
    r.error = "CreateDeckLinkIteratorInstance() failed (is Desktop Video installed?)";
    return r;
  }

  IDeckLink* dl = nullptr;
  int idx = 0;

  while (it->Next(&dl) == S_OK) {
    if (idx == wantedIndex) {
      r.found = true;

      const char* nameC = nullptr;
      dl->GetDisplayName(&nameC);
      r.name = safeStr(nameC);

      IDeckLinkConfiguration* cfg = nullptr;
      if (dl->QueryInterface(IID_IDeckLinkConfiguration, (void**)&cfg) != S_OK || !cfg) {
        r.error = "No IDeckLinkConfiguration interface";
        dl->Release();
        dl = nullptr;
        break;
      }

      r.supported = true;

      int64_t currentMode = 0;
      if (cfg->GetInt(bmdDeckLinkConfigVideoOutputIdleOperation, &currentMode) != S_OK) {
        r.error = "Cannot read bmdDeckLinkConfigVideoOutputIdleOperation";
        cfg->Release();
        dl->Release();
        dl = nullptr;
        break;
      }

      r.readOk = true;
      r.currentMode = currentMode;

      if (cfg->SetInt(bmdDeckLinkConfigVideoOutputIdleOperation, targetMode) != S_OK) {
        r.error = "Failed to set bmdDeckLinkConfigVideoOutputIdleOperation";
        cfg->Release();
        dl->Release();
        dl = nullptr;
        break;
      }

      r.setOk = true;

      // Persist if supported (not required, but useful)
      cfg->WriteConfigurationToPreferences();

      int64_t verifyMode = currentMode;
      if (cfg->GetInt(bmdDeckLinkConfigVideoOutputIdleOperation, &verifyMode) != S_OK) {
        r.error = "Cannot re-read idle operation for verification";
        cfg->Release();
        dl->Release();
        dl = nullptr;
        break;
      }

      r.finalMode = verifyMode;
      r.verifyOk = (verifyMode == targetMode);

      cfg->Release();
      dl->Release();
      dl = nullptr;
      break;
    }

    dl->Release();
    dl = nullptr;
    idx++;
  }

  it->Release();

  if (!r.found && r.error.empty())
    r.error = "Index out of range";

  return r;
}

static int cmd_list_json() {
  IDeckLinkIterator* it = makeIterator();
  if (!it) {
    std::printf("{\"ok\":false,\"error\":\"CreateDeckLinkIteratorInstance() failed\"}\n");
    return 2;
  }

  std::printf("{\"ok\":true,\"devices\":[");
  bool first = true;

  IDeckLink* dl = nullptr;
  int idx = 0;
  while (it->Next(&dl) == S_OK) {
    const char* nameC = nullptr;
    dl->GetDisplayName(&nameC);
    std::string name = safeStr(nameC);

    bool supported = false;
    bool readable = false;
    bool levelA = false;
    bool idleReadable = false;
    int64_t idleMode = 0;

    IDeckLinkConfiguration* cfg = nullptr;
    if (dl->QueryInterface(IID_IDeckLinkConfiguration, (void**)&cfg) == S_OK && cfg) {
      supported = true;
      if (cfg->GetFlag(bmdDeckLinkConfigSMPTELevelAOutput, &levelA) == S_OK) {
        readable = true;
      }
      if (cfg->GetInt(bmdDeckLinkConfigVideoOutputIdleOperation, &idleMode) == S_OK) {
        idleReadable = true;
      }
      cfg->Release();
    }

    if (!first) std::printf(",");
    first = false;

    std::printf(
      "{\"index\":%d,\"name\":\"%s\",\"supported\":%s,\"readable\":%s",
      idx,
      jsonEscape(name).c_str(),
      supported ? "true" : "false",
      readable ? "true" : "false"
    );

    if (readable) {
      std::printf(",\"level\":\"%s\",\"levelA\":%s", levelA ? "A" : "B", levelA ? "true" : "false");
    } else {
      std::printf(",\"level\":null,\"levelA\":null");
    }

    std::printf(",\"idleReadable\":%s", idleReadable ? "true" : "false");
    if (idleReadable) {
      std::printf(",\"idle\":\"%s\"", idleModeName(idleMode));
    } else {
      std::printf(",\"idle\":null");
    }

    std::printf("}");

    dl->Release();
    dl = nullptr;
    idx++;
  }

  std::printf("]}\n");
  it->Release();
  return 0;
}

static int cmd_toggle_json(int index) {
  ToggleResult r = toggle_one_by_index(index);

  bool ok = r.found && r.supported && r.readOk && r.setOk && r.verifyOk;

  std::printf("{\"ok\":%s,", ok ? "true" : "false");
  std::printf("\"index\":%d,", index);
  std::printf("\"found\":%s,", r.found ? "true" : "false");
  std::printf("\"name\":\"%s\",", jsonEscape(r.name).c_str());
  std::printf("\"supported\":%s,", r.supported ? "true" : "false");
  std::printf("\"readOk\":%s,", r.readOk ? "true" : "false");
  std::printf("\"setOk\":%s,", r.setOk ? "true" : "false");
  std::printf("\"verifyOk\":%s,", r.verifyOk ? "true" : "false");

  if (r.readOk) {
    std::printf("\"was\":\"%s\",\"target\":\"%s\",", r.currentA ? "A" : "B", r.targetA ? "A" : "B");
  } else {
    std::printf("\"was\":null,\"target\":null,");
  }
  if (r.setOk) {
    std::printf("\"now\":\"%s\",", r.finalA ? "A" : "B");
  } else {
    std::printf("\"now\":null,");
  }

  std::printf("\"error\":%s}\n",
    r.error.empty() ? "null" : ("\"" + jsonEscape(r.error) + "\"").c_str()
  );

  return ok ? 0 : 5;
}

static int cmd_toggle_all_json() {
  // First count devices
  IDeckLinkIterator* it = makeIterator();
  if (!it) {
    std::printf("{\"ok\":false,\"error\":\"CreateDeckLinkIteratorInstance() failed\"}\n");
    return 2;
  }

  int count = 0;
  IDeckLink* dl = nullptr;
  while (it->Next(&dl) == S_OK) {
    count++;
    dl->Release();
    dl = nullptr;
  }
  it->Release();

  std::printf("{\"ok\":true,\"count\":%d,\"results\":[", count);
  bool first = true;
  int failures = 0;

  for (int i = 0; i < count; i++) {
    ToggleResult r = toggle_one_by_index(i);
    bool ok = r.found && r.supported && r.readOk && r.setOk && r.verifyOk;
    if (!ok) failures++;

    if (!first) std::printf(",");
    first = false;

    std::printf("{\"index\":%d,", i);
    std::printf("\"ok\":%s,", ok ? "true" : "false");
    std::printf("\"found\":%s,", r.found ? "true" : "false");
    std::printf("\"name\":\"%s\",", jsonEscape(r.name).c_str());
    std::printf("\"supported\":%s,", r.supported ? "true" : "false");
    std::printf("\"readOk\":%s,", r.readOk ? "true" : "false");
    std::printf("\"setOk\":%s,", r.setOk ? "true" : "false");
    std::printf("\"verifyOk\":%s,", r.verifyOk ? "true" : "false");

    if (r.readOk) {
      std::printf("\"was\":\"%s\",\"target\":\"%s\",", r.currentA ? "A" : "B", r.targetA ? "A" : "B");
    } else {
      std::printf("\"was\":null,\"target\":null,");
    }
    if (r.setOk) {
      std::printf("\"now\":\"%s\",", r.finalA ? "A" : "B");
    } else {
      std::printf("\"now\":null,");
    }

    std::printf("\"error\":%s}", r.error.empty() ? "null" : ("\"" + jsonEscape(r.error) + "\"").c_str());
  }

  std::printf("],\"failures\":%d,\"allOk\":%s}\n", failures, failures == 0 ? "true" : "false");
  return failures == 0 ? 0 : 6;
}

static void print_idle_result_fields(const IdleResult& r, bool ok) {
  std::printf("\"ok\":%s,", ok ? "true" : "false");
  std::printf("\"found\":%s,", r.found ? "true" : "false");
  std::printf("\"name\":\"%s\",", jsonEscape(r.name).c_str());
  std::printf("\"supported\":%s,", r.supported ? "true" : "false");
  std::printf("\"readOk\":%s,", r.readOk ? "true" : "false");
  std::printf("\"setOk\":%s,", r.setOk ? "true" : "false");
  std::printf("\"verifyOk\":%s,", r.verifyOk ? "true" : "false");

  if (r.readOk) {
    std::printf("\"was\":\"%s\",", idleModeName(r.currentMode));
  } else {
    std::printf("\"was\":null,");
  }
  std::printf("\"target\":\"%s\",", idleModeName(r.targetMode));
  if (r.setOk) {
    std::printf("\"now\":\"%s\",", idleModeName(r.finalMode));
  } else {
    std::printf("\"now\":null,");
  }

  std::printf("\"error\":%s", r.error.empty() ? "null" : ("\"" + jsonEscape(r.error) + "\"").c_str());
}

static int cmd_set_idle_json(int index, int64_t targetMode) {
  IdleResult r = set_idle_one_by_index(index, targetMode);

  bool ok = r.found && r.supported && r.readOk && r.setOk && r.verifyOk;

  std::printf("{\"index\":%d,", index);
  print_idle_result_fields(r, ok);
  std::printf("}\n");

  return ok ? 0 : 5;
}

static int cmd_set_idle_all_json(int64_t targetMode) {
  // First count devices
  IDeckLinkIterator* it = makeIterator();
  if (!it) {
    std::printf("{\"ok\":false,\"error\":\"CreateDeckLinkIteratorInstance() failed\"}\n");
    return 2;
  }

  int count = 0;
  IDeckLink* dl = nullptr;
  while (it->Next(&dl) == S_OK) {
    count++;
    dl->Release();
    dl = nullptr;
  }
  it->Release();

  std::printf("{\"ok\":true,\"count\":%d,\"target\":\"%s\",\"results\":[",
    count, idleModeName(targetMode));
  bool first = true;
  int failures = 0;

  for (int i = 0; i < count; i++) {
    IdleResult r = set_idle_one_by_index(i, targetMode);
    bool ok = r.found && r.supported && r.readOk && r.setOk && r.verifyOk;
    if (!ok) failures++;

    if (!first) std::printf(",");
    first = false;

    std::printf("{\"index\":%d,", i);
    print_idle_result_fields(r, ok);
    std::printf("}");
  }

  std::printf("],\"failures\":%d,\"allOk\":%s}\n", failures, failures == 0 ? "true" : "false");
  return failures == 0 ? 0 : 6;
}

int main(int argc, char** argv) {
  if (argc < 2) {
    printUsage(argv[0]);
    return 1;
  }

  if (std::strcmp(argv[1], "list-json") == 0) return cmd_list_json();

  if (std::strcmp(argv[1], "toggle-json") == 0) {
    if (argc != 3) { printUsage(argv[0]); return 1; }
    return cmd_toggle_json(std::atoi(argv[2]));
  }

  if (std::strcmp(argv[1], "toggle-all-json") == 0) return cmd_toggle_all_json();

  if (std::strcmp(argv[1], "set-idle-json") == 0) {
    if (argc != 4) { printUsage(argv[0]); return 1; }
    int64_t mode = 0;
    if (!parseIdleMode(argv[3], &mode)) { printUsage(argv[0]); return 1; }
    return cmd_set_idle_json(std::atoi(argv[2]), mode);
  }

  if (std::strcmp(argv[1], "set-idle-all-json") == 0) {
    if (argc != 3) { printUsage(argv[0]); return 1; }
    int64_t mode = 0;
    if (!parseIdleMode(argv[2], &mode)) { printUsage(argv[0]); return 1; }
    return cmd_set_idle_all_json(mode);
  }

  printUsage(argv[0]);
  return 1;
}