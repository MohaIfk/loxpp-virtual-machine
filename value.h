#pragma once
#include <cassert>
#include "common.h"

#if defined(__GNUC__) || defined(__clang__)
#define FORCE_INLINE inline
__attribute__((always_inline))
#else
#define FORCE_INLINE inline
#endif


struct lox_value {
  uint64_t meta; // [flages (56) | len(4) | tag(4)]
  uint64_t payload; // raw: int64, double bits, ptr, up to 8 inline bytes
  /*
   * In right environment and conditions I expect lox_value128 to be:
   * Size: 16 bytes
   * Alignment: 8 bytes
   * i will add a static_assert somewhere
   */

  // Layout constants
  static constexpr unsigned tag_bits = 4;
  static constexpr unsigned len_bits = 4; // supports 0..15 we use 0..8
  static constexpr unsigned tag_shift = 0;
  static constexpr unsigned len_shift = tag_shift + tag_bits;
  static constexpr uint64_t tag_mask = (1ull << tag_bits) - 1ull;
  static constexpr uint64_t len_mask = ((1ull << len_bits) - 1ull) << len_shift;

  // Frame mask convering tag+len only (used in equality)
  static constexpr uint64_t meta_content_mask = ((1ull << (tag_bits + len_bits)) - 1ull);

  // Flag start at bit (tag_bits + len_bits)
  static constexpr unsigned flags_shift = tag_bits + len_bits;
  static constexpr uint64_t flag_gc_mark = (1ull << flags_shift); // i don't know if Robert will add a GC later in his book, so I reserve it early
  // my future me to add any new flag: (uint64_t)(1ull << (flags_shift + n))
  // maybe we can add the type of what we are pointing too (like instead of pointing on a general struct that will direct us later we store the info here in the main one <reduce operation and space and it's more short to implement>)

  // Types
  static constexpr uint64_t t_int = 0x0;
  static constexpr uint64_t t_double = 0x1;
  static constexpr uint64_t t_bool = 0x2;
  static constexpr uint64_t t_nil = 0x3;
  static constexpr uint64_t t_obj = 0x4; // pointer to heap object TODO: implement basic object for string and array objects
  static constexpr uint64_t t_str = 0x5; // inline 1..8 bytes (if the string is 8 bytes long or less we store it derictly in the payload for fast operation
  // we have 4 bits for tag which means 16 different types we used 6 we can implement others if we need but i think we will only need those :>

  // Helper to build meta field
  FORCE_INLINE static uint64_t make_meta_taglen(uint64_t tag, uint64_t len = 0) {
    return ((len << len_shift) & len_mask) | ((tag << tag_shift) & tag_mask);
  }

  // Factories
  FORCE_INLINE static lox_value128 makeInt(int64_t x) {
    lox_value128 v;
    v.meta = make_meta_taglen(t_int, 0);
    v.payload = static_cast<uint64_t>(x);
    return v;
  }

  FORCE_INLINE static lox_value128 makeDouble(double d) {
    lox_value128 v;
    v.meta = make_meta_taglen(t_double, 0);
    uint64_t bits;
    static_assert(sizeof(double) == sizeof(uint64_t));
    std::memcpy(&bits, &d, sizeof(bits));
    v.payload = bits;
    return v;
  }

  FORCE_INLINE static lox_value128 makeBool(bool b) {
    lox_value128 v;
    v.meta = make_meta_taglen(t_bool, 0);
    v.payload = b ? 1ull : 0ull;
    return v;
  }

  FORCE_INLINE static lox_value128 makeNil() {
    lox_value128 v;
    v.meta = make_meta_taglen(t_nil, 0);
    v.payload = 0;
    return v;
  }

  // Oh no template!
  template <typename T> requires std::is_pointer_v<T*>
  FORCE_INLINE static lox_value128 makeObj(T* ptr) {
    // redundancy but won't hurt XD
    static_assert(std::is_pointer_v<T*>, "makeObj expects pointer type");
    lox_value128 v;
    v.meta = make_meta_taglen(t_obj, 0);
    // I think I am playing with fire (single bit flip, and we will use payload as ptr!)
    v.payload = reinterpret_cast<uint64_t>(ptr);
    return v;
  }

  FORCE_INLINE static lox_value128 makeStr(const char* bytes, uint8_t len) {
    assert(len >= 1 && len <= 8);
    /* if you ask why len >= 1 and not allow 0 as length
     * my response will be I am not sure if you can call memcpy with 0 and i don't want a branch (len==0) in this part of code
     * also if you can push null strings so you can make the bytes nullptr is it safe to call
     * memcpy(&tmp, nullptr, 0);
     * I will go search that and make the necessary changement (i also want 0 length strings)
     * so we can support "" + 5 = "5"; because now "" is transformed to nil which make "" + 5 = nil + 5 = 5
     */
    lox_value128 v;
    v.meta = make_meta_taglen(t_str, len); // i almost forget to pass len hhh
    // zero payload then copy len bytes
    uint64_t tmp = 0;
    std::memcpy(&tmp, bytes, len); // safe: copies only len bytes, rest zero
    v.payload = tmp;
    return v;
  }

  // Accessors
  FORCE_INLINE uint64_t tag() const { return meta & tag_mask; }
  FORCE_INLINE uint8_t len() const { return static_cast<uint8_t>((meta & len_mask) >> len_shift); }

  FORCE_INLINE bool isInt() const { return tag() == t_int; }
  FORCE_INLINE bool isNumber() const { return tag() == t_int || tag() == t_double || tag() == t_bool; } // if we want implicit casting :X, I don't know if we can make nil convert to 0
  FORCE_INLINE bool isDouble() const { return tag() == t_double; }
  FORCE_INLINE bool isBool() const { return tag() == t_bool; }
  FORCE_INLINE bool isNil() const { return tag() == t_nil; }
  FORCE_INLINE bool isObj() const { return tag() == t_obj; }
  FORCE_INLINE bool isStr() const { return tag() == t_str; }
  // I think that isStr may be confusing in the future (how to know if it's a ptr to a string struct or an embedded str) in high level implementation you don't want to see that it's confusing :<

  // We need to check to type first
  FORCE_INLINE int64_t asInt() const { return static_cast<int64_t>(payload); }
  FORCE_INLINE double asDouble() const {
    double d;
    // compilers optimize this to MOV (I hope so :>)
    std::memcpy(&d, &payload, sizeof(d));
    return d;
  }
  FORCE_INLINE bool asBool() const { return (payload & 1ull) != 0; }
  // Oh no, another template
  template<typename T> requires std::is_pointer_v<T*>
  FORCE_INLINE T* asObj() const {
    return reinterpret_cast<T*>(static_cast<uintptr_t>(payload));
  }
  FORCE_INLINE uint8_t asStr(char out[8]) const {
    const uint8_t l = len();
    assert(l >= 1 && l <= 8);
    std::memcpy(out, &l, sizeof(l)); // copy exactly l bytes;
    return l;
  }

  // Branchless-like equality (sounds amazing hhh)
  FORCE_INLINE bool equals(const lox_value128& o) const {
    uint64_t a_meta = meta & meta_content_mask;
    uint64_t b_meta = o.meta & meta_content_mask;
    return (a_meta == b_meta) & (payload == o.payload);
  }

  // fast hash (simple, fast mixer)
  // it will help in heavy comparision
  // * it's not a cryptographic hash
  FORCE_INLINE uint64_t fastHash() const {
    uint64_t a = (meta & meta_content_mask) + 0x9e3779b97f4a7c15ull;
    uint64_t b = payload;
    a ^= (b >> 33) + (b << 11);
    b ^= (a >> 29) + (a << 7);
    /*
     * if we want a final avalanche
     * we can use MurmurHash3 finilizer style:
     * uint64_t h = a ^ b;
     * h ^= h >> 33;
     * h *= 0xff51afd7ed558ccdull;
     * h ^= h >> 33;
     * return h;
     * but this adds 4 more operations for marginal benefit,
     * i think the original is the better trade-off :>
     */
    return a ^ b;
  }

  // GC helpers (operate only on flag bit)
  // I don't think toggling GC flags at equality-critical times is a good idea,
  // flags are masked out in equals but set/clearing them still writes meta
  // and can cause store-store hazards if done concurrently.
  FORCE_INLINE void setGCMark() { meta |= flag_gc_mark; }
  FORCE_INLINE void clearGCMark() { meta &= ~flag_gc_mark; }
  FORCE_INLINE bool isGCMark() const { return (meta & flag_gc_mark) != 0; }

  // Type name for debugging
  FORCE_INLINE const char* typeName() const {
    switch(tag()) {
      case t_int: return "int";
      case t_double: return "double";
      case t_bool: return "bool";
      case t_nil: return "nil";
      case t_obj: return "object";
      case t_str: return "string";
      default: return "unknown";
    }
  }

  FORCE_INLINE void printValue() const {
    switch(tag()) {
      case t_int:
        std::cout << asInt(); break;
      case t_double:
        std::cout << asDouble(); break;
      case t_bool:
        std::cout << (asBool() ? "true" : "false"); break;
      case t_nil:
        std::cout << "nil"; break;
      case t_obj:
        std::cout << "object"; break;
      case t_str:
        char buffer[8];
        if (const uint8_t len = asStr(buffer); len == 0) {
          std::cout << "\"\"";
        } else {
          std::cout << std::string_view(buffer, len);
        }
        break;
      default:
        std::cout << "unknown"; break;
    }
  }
};

// Safety checks
static_assert(sizeof(uint64_t) == 8, "Expect 64-bit integer uint64_t"); // maybe we are on a 32-bit machine
static_assert(sizeof(lox_value128) == 16, "sizeof lox_value128 must be 16-bytes");
static_assert(alignof(lox_value128) == 8, "alignof lox_value128 must be 8-bytes");
