#pragma once

bool (*orig_bypass)(void *ins);
bool hook_bypass(void *ins) {
    return false;
}

#if defined(__aarch64__)

inline const char *armFalse = "00 00 80 D2 C0 03 5F D6";

#endif

struct range {
    uintptr_t Irt, Ind;
    struct Iter {
      uintptr_t val;
      bool operator!=(const Iter& it) const {
        return val <= it.val;
      }
      uintptr_t operator*() const {
        return val;
      }
      void operator++() {
        val += 4;
      }
    };
    Iter begin() const {
      return {Irt};
    }
    Iter end() const {
      return {Ind};
    }
};

inline void InitializeProtection() {

    Tools::Hook((void*)getAbsoluteAddress(OBFUSCATE("libanogs.so"), 0x21548C), (void*)hook_bypass, (void**)&orig_bypass);
    Tools::Hook((void*)getAbsoluteAddress(OBFUSCATE("libanogs.so"), 0x216A60), (void*)hook_bypass, (void**)&orig_bypass);
    Tools::Hook((void*)getAbsoluteAddress(OBFUSCATE("libanogs.so"), 0x1FEC40), (void*)hook_bypass, (void**)&orig_bypass);
    Tools::Hook((void*)getAbsoluteAddress(OBFUSCATE("libanogs.so"), 0x473E74), (void*)hook_bypass, (void**)&orig_bypass);
    Tools::Hook((void*)getAbsoluteAddress(OBFUSCATE("libanogs.so"), 0x4731D0), (void*)hook_bypass, (void**)&orig_bypass);
    Tools::Hook((void*)getAbsoluteAddress(OBFUSCATE("libanogs.so"), 0x4BF364), (void*)hook_bypass, (void**)&orig_bypass);
    Tools::Hook((void*)getAbsoluteAddress(OBFUSCATE("libanogs.so"), 0x4BC464), (void*)hook_bypass, (void**)&orig_bypass);

}
