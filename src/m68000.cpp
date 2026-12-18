/* SPDX-License-Identifier: Unlicense */

#include "m68000.hpp"

#include "highlight.hpp"

#include <string>
#include <vector>

namespace codeit {
namespace {

constexpr unsigned kDn = 1u << 0;
constexpr unsigned kAn = 1u << 1;
constexpr unsigned kInd = 1u << 2;
constexpr unsigned kPost = 1u << 3;
constexpr unsigned kPre = 1u << 4;
constexpr unsigned kDisp = 1u << 5;
constexpr unsigned kIndex = 1u << 6;
constexpr unsigned kAbs = 1u << 7;
constexpr unsigned kPc = 1u << 8;
constexpr unsigned kImm = 1u << 9;

constexpr unsigned kData = kDn | kInd | kPost | kPre | kDisp | kIndex | kAbs | kPc | kImm;
constexpr unsigned kDataAlt = kDn | kInd | kPost | kPre | kDisp | kIndex | kAbs;
constexpr unsigned kMemAlt = kInd | kPost | kPre | kDisp | kIndex | kAbs;
constexpr unsigned kControl = kInd | kDisp | kIndex | kAbs | kPc;
constexpr unsigned kAlter = kDn | kAn | kInd | kPost | kPre | kDisp | kIndex | kAbs;
constexpr unsigned kAll = kData | kAn;
constexpr unsigned kBitRead = kDn | kInd | kPost | kPre | kDisp | kIndex | kAbs | kPc;
constexpr unsigned kMovemTo = kInd | kDisp | kIndex | kAbs | kPre;
constexpr unsigned kMovemFrom = kInd | kDisp | kIndex | kAbs | kPc | kPost;

constexpr unsigned kSzB = 1u << 0;
constexpr unsigned kSzW = 1u << 1;
constexpr unsigned kSzL = 1u << 2;
constexpr unsigned kSzS = 1u << 3;

const char* kUnknown = "Unknown mnemonic.";
const char* kSize = "That size is not legal.";
const char* kMode = "That addressing mode is not legal.";
const char* kRange = "That immediate is out of range.";
const char* k010 = "That needs the 68010.";
const char* k020 = "That needs the 68020.";
const char* kUnchecked = "Unchecked.";
const char* kA5 = "That needs A5.";

enum class Form {
  None,
  One,
  Both,
  Logic,
  Cmp,
  DnEa,
  Adda,
  Move,
  Moveq,
  Quick,
  ImmEa,
  ImmCcr,
  Shift,
  Bit,
  Branch,
  Dbcc,
  Trap,
  Stop,
  Lea,
  Link,
  Unlk,
  Exg,
  Ext,
  Swap,
  Addx,
  Abcd,
  Cmpm,
  Movem,
  Movep,
  Chk,
  Mul
};

enum class Kind {
  Bad,
  Empty,
  Dn,
  An,
  Ind,
  Post,
  Pre,
  Disp,
  Index,
  Abs,
  PcDisp,
  PcIndex,
  Imm,
  Sr,
  Ccr,
  Usp,
  Scaled,
  ScaledPc,
  MemInd,
  MemIndPc
};

enum class Word { None, Op, Dir, Cpu010, Cpu020, Trap };

struct Op {
  const char* name;
  Form form;
  unsigned sizes;
  unsigned sizes020;
  unsigned ea;
  unsigned extra;
};

struct Ea {
  Kind kind = Kind::Bad;
  long long imm = 0;
  bool known = false;
};

const Op kOps[] = {
    {"ABCD", Form::Abcd, kSzB, 0, 0, 0},
    {"ADD", Form::Both, kSzB | kSzW | kSzL, 0, 0, 0},
    {"ADDA", Form::Adda, kSzW | kSzL, 0, 0, 0},
    {"ADDI", Form::ImmEa, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"ADDQ", Form::Quick, kSzB | kSzW | kSzL, 0, kAlter, 0},
    {"ADDX", Form::Addx, kSzB | kSzW | kSzL, 0, 0, 0},
    {"AND", Form::Logic, kSzB | kSzW | kSzL, 0, 0, 0},
    {"ANDI", Form::ImmCcr, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"ASL", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"ASR", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"BCC", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BCS", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BEQ", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BGE", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BGT", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BHI", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BHS", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BLE", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BLO", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BLS", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BLT", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BMI", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BNE", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BPL", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BRA", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BSR", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BVC", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BVS", Form::Branch, kSzS | kSzW, kSzL, 0, 0},
    {"BCHG", Form::Bit, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"BCLR", Form::Bit, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"BSET", Form::Bit, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"BTST", Form::Bit, kSzB | kSzW | kSzL, 0, kBitRead, 0},
    {"CHK", Form::Chk, kSzW, kSzL, kData, 0},
    {"CLR", Form::One, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"CMP", Form::Cmp, kSzB | kSzW | kSzL, 0, 0, 0},
    {"CMPA", Form::Adda, kSzW | kSzL, 0, 0, 0},
    {"CMPI", Form::ImmEa, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"CMPM", Form::Cmpm, kSzB | kSzW | kSzL, 0, 0, 0},
    {"DBCC", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBCS", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBEQ", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBF", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBGE", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBGT", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBHI", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBHS", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBLE", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBLO", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBLS", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBLT", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBMI", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBNE", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBPL", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBRA", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBT", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBVC", Form::Dbcc, kSzW, 0, 0, 0},
    {"DBVS", Form::Dbcc, kSzW, 0, 0, 0},
    {"DIVS", Form::Mul, kSzW, kSzL, kData, 0},
    {"DIVU", Form::Mul, kSzW, kSzL, kData, 0},
    {"EOR", Form::DnEa, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"EORI", Form::ImmCcr, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"EXG", Form::Exg, kSzL, 0, 0, 0},
    {"EXT", Form::Ext, kSzW | kSzL, kSzB, 0, 0},
    {"ILLEGAL", Form::None, 0, 0, 0, 0},
    {"JMP", Form::One, 0, 0, kControl, 0},
    {"JSR", Form::One, 0, 0, kControl, 0},
    {"LEA", Form::Lea, kSzL, 0, kControl, 0},
    {"LINK", Form::Link, kSzW, kSzL, 0, 0},
    {"LSL", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"LSR", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"MOVE", Form::Move, kSzB | kSzW | kSzL, 0, 0, 0},
    {"MOVEA", Form::Adda, kSzW | kSzL, 0, 0, 0},
    {"MOVEQ", Form::Moveq, kSzL, 0, 0, 0},
    {"MOVEM", Form::Movem, kSzW | kSzL, 0, 0, 0},
    {"MOVEP", Form::Movep, kSzW | kSzL, 0, 0, 0},
    {"MULS", Form::Mul, kSzW, kSzL, kData, 0},
    {"MULU", Form::Mul, kSzW, kSzL, kData, 0},
    {"NBCD", Form::One, kSzB, 0, kDataAlt, 0},
    {"NEG", Form::One, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"NEGX", Form::One, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"NOP", Form::None, 0, 0, 0, 0},
    {"NOT", Form::One, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"OR", Form::Logic, kSzB | kSzW | kSzL, 0, 0, 0},
    {"ORI", Form::ImmCcr, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"PEA", Form::One, kSzL, 0, kControl, 0},
    {"RESET", Form::None, 0, 0, 0, 0},
    {"ROL", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"ROR", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"ROXL", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"ROXR", Form::Shift, kSzB | kSzW | kSzL, 0, kMemAlt, 0},
    {"RTE", Form::None, 0, 0, 0, 0},
    {"RTR", Form::None, 0, 0, 0, 0},
    {"RTS", Form::None, 0, 0, 0, 0},
    {"SBCD", Form::Abcd, kSzB, 0, 0, 0},
    {"SCC", Form::One, kSzB, 0, kDataAlt, 0},
    {"SCS", Form::One, kSzB, 0, kDataAlt, 0},
    {"SEQ", Form::One, kSzB, 0, kDataAlt, 0},
    {"SF", Form::One, kSzB, 0, kDataAlt, 0},
    {"SGE", Form::One, kSzB, 0, kDataAlt, 0},
    {"SGT", Form::One, kSzB, 0, kDataAlt, 0},
    {"SHI", Form::One, kSzB, 0, kDataAlt, 0},
    {"SHS", Form::One, kSzB, 0, kDataAlt, 0},
    {"SLE", Form::One, kSzB, 0, kDataAlt, 0},
    {"SLO", Form::One, kSzB, 0, kDataAlt, 0},
    {"SLS", Form::One, kSzB, 0, kDataAlt, 0},
    {"SLT", Form::One, kSzB, 0, kDataAlt, 0},
    {"SMI", Form::One, kSzB, 0, kDataAlt, 0},
    {"SNE", Form::One, kSzB, 0, kDataAlt, 0},
    {"SPL", Form::One, kSzB, 0, kDataAlt, 0},
    {"ST", Form::One, kSzB, 0, kDataAlt, 0},
    {"SVC", Form::One, kSzB, 0, kDataAlt, 0},
    {"SVS", Form::One, kSzB, 0, kDataAlt, 0},
    {"STOP", Form::Stop, kSzW, 0, 0, 0},
    {"SUB", Form::Both, kSzB | kSzW | kSzL, 0, 0, 0},
    {"SUBA", Form::Adda, kSzW | kSzL, 0, 0, 0},
    {"SUBI", Form::ImmEa, kSzB | kSzW | kSzL, 0, kDataAlt, 0},
    {"SUBQ", Form::Quick, kSzB | kSzW | kSzL, 0, kAlter, 0},
    {"SUBX", Form::Addx, kSzB | kSzW | kSzL, 0, 0, 0},
    {"SWAP", Form::Swap, kSzW, 0, 0, 0},
    {"TAS", Form::One, kSzB, 0, kDataAlt, 0},
    {"TRAP", Form::Trap, 0, 0, 0, 0},
    {"TRAPV", Form::None, 0, 0, 0, 0},
    {"TST", Form::One, kSzB | kSzW | kSzL, 0, kDataAlt, kAn | kPc | kImm},
    {"UNLK", Form::Unlk, 0, 0, 0, 0},
};

const char* kCpu010[] = {"BKPT", "MOVEC", "MOVES", "RTD"};

const char* kCpu020[] = {"BFCHG",  "BFCLR",  "BFEXTS", "BFEXTU", "BFFFO",  "BFINS",  "BFSET",
                         "BFTST",  "CALLM",  "CAS",    "CAS2",   "CHK2",   "CMP2",   "EXTB",
                         "PACK",   "RTM",    "UNPK",   "TRAPCC", "TRAPCS", "TRAPEQ", "TRAPF",
                         "TRAPGE", "TRAPGT", "TRAPHI", "TRAPLE", "TRAPLS", "TRAPLT", "TRAPMI",
                         "TRAPNE", "TRAPPL", "TRAPT",  "TRAPVC", "TRAPVS"};

const char* kDirectives[] = {
    "ALIGN",   "BASE",    "BSS",     "CNOP",    "COMMENT", "COMMON", "CPU32",  "DATA",    "DC",
    "DCB",     "DS",      "ECHO",    "ELSE",    "END",     "ENDC",   "ENDIF",  "ENDM",    "ENDR",
    "EQU",     "EQUR",    "EQUS",    "EVEN",    "EXTERN",  "FAIL",   "GLOBAL", "IDNT",    "IF",
    "IFC",     "IFD",     "IFEQ",    "IFGE",    "IFGT",    "IFLE",   "IFLT",   "IFNC",    "IFND",
    "IFNE",    "INCBIN",  "INCLUDE", "LIST",    "LLEN",    "LOCAL",  "MACRO",  "MACHINE", "MASK2",
    "MC68000", "MC68010", "MC68020", "MC68030", "MC68040", "MEXIT",  "NARG",   "NOLIST",  "OFFSET",
    "OPT",     "ORG",     "OUTPUT",  "PAGE",    "PLEN",    "PRINTT", "PUBLIC", "REG",     "REPT",
    "RORG",    "RS",      "RSRESET", "RSSET",   "SECTION", "SET",    "TEXT",   "TITLE",   "TTL",
    "XDEF",    "XREF",
};

bool is_space(unsigned char c)
{
  return c == ' ' || c == '\t';
}

bool is_digit(unsigned char c)
{
  return c >= '0' && c <= '9';
}

bool is_letter(unsigned char c)
{
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

bool is_word(unsigned char c)
{
  return is_letter(c) || is_digit(c) || c == '_' || c == '@' || c == '$';
}

std::string upper_copy(std::string text)
{
  for (char& ch : text) {
    const unsigned char c = static_cast<unsigned char>(ch);
    if (c >= 'a' && c <= 'z')
      ch = static_cast<char>(c - 'a' + 'A');
  }
  return text;
}

void skip_space(const std::string& text, std::size_t& i)
{
  while (i < text.size() && is_space(static_cast<unsigned char>(text[i])))
    ++i;
}

std::string trim_copy(const std::string& text)
{
  std::size_t begin = 0;
  while (begin < text.size() && is_space(static_cast<unsigned char>(text[begin])))
    ++begin;
  std::size_t end = text.size();
  while (end > begin && is_space(static_cast<unsigned char>(text[end - 1])))
    --end;
  return text.substr(begin, end - begin);
}

std::string strip_comment(const std::string& text)
{
  bool quote = false;
  char which = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    if (quote) {
      if (ch == which) {
        if (i + 1 < text.size() && text[i + 1] == which)
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (ch == '"' || ch == '\'') {
      quote = true;
      which = ch;
      continue;
    }
    if (ch == ';')
      return text.substr(0, i);
  }
  return text;
}

void add_note(std::vector<M68kNote>& notes, int line, const char* message)
{
  notes.push_back(M68kNote{line, message});
}

bool fail(std::vector<M68kNote>& notes, int line, const char* message)
{
  add_note(notes, line, message);
  return false;
}

const Op* find_op(const std::string& name)
{
  for (const Op& op : kOps) {
    if (name == op.name)
      return &op;
  }
  return nullptr;
}

bool listed(const char* const* names, std::size_t count, const std::string& name)
{
  for (std::size_t i = 0; i < count; ++i) {
    if (name == names[i])
      return true;
  }
  return false;
}

bool is_directive(const std::string& name)
{
  return listed(kDirectives, sizeof(kDirectives) / sizeof(kDirectives[0]), name);
}

bool is_010(const std::string& name)
{
  return listed(kCpu010, sizeof(kCpu010) / sizeof(kCpu010[0]), name);
}

bool is_020(const std::string& name)
{
  return listed(kCpu020, sizeof(kCpu020) / sizeof(kCpu020[0]), name);
}

bool is_macro_name(const std::vector<std::string>& macros, const std::string& name)
{
  for (const std::string& macro : macros) {
    if (macro == name)
      return true;
  }
  return false;
}

std::string read_word(const std::string& text, std::size_t& i)
{
  skip_space(text, i);
  if (i >= text.size())
    return {};
  const unsigned char ch = static_cast<unsigned char>(text[i]);
  if (ch != '.' && !is_word(ch))
    return {};
  const std::size_t begin = i++;
  if (ch == '.' && (i >= text.size() || !is_word(static_cast<unsigned char>(text[i])))) {
    i = begin;
    return {};
  }
  while (i < text.size()) {
    const unsigned char c = static_cast<unsigned char>(text[i]);
    if (!is_word(c) && c != '.')
      break;
    ++i;
  }
  return text.substr(begin, i - begin);
}

bool is_trap_word(const std::string& word, char size);

Word classify_word(const std::string& raw, std::string& name, char& size)
{
  std::string word = upper_copy(raw);
  bool local = false;
  if (!word.empty() && word[0] == '.') {
    local = true;
    word = word.substr(1);
  }
  size = 0;
  const auto dot = word.rfind('.');
  if (dot != std::string::npos && dot > 0 && dot + 2 == word.size() &&
      is_letter(static_cast<unsigned char>(word.back()))) {
    size = word.back();
    word = word.substr(0, dot);
  }
  name = word;
  if (word.empty())
    return Word::None;
  if (is_directive(word))
    return Word::Dir;
  if (local)
    return Word::None;
  if (is_trap_word(word, size))
    return Word::Trap;
  if (is_010(word))
    return Word::Cpu010;
  if (is_020(word))
    return Word::Cpu020;
  if (find_op(word) != nullptr)
    return Word::Op;
  return Word::None;
}

bool is_dn(const std::string& name)
{
  return name.size() == 2 && name[0] == 'D' && name[1] >= '0' && name[1] <= '7';
}

bool is_an(const std::string& name)
{
  if (name == "SP")
    return true;
  return name.size() == 2 && name[0] == 'A' && name[1] >= '0' && name[1] <= '7';
}

bool is_pc(const std::string& name)
{
  return name == "PC";
}

bool is_reglist(const std::string& name)
{
  if (name.empty() || name.find('(') != std::string::npos)
    return false;
  int count = 0;
  std::size_t i = 0;
  while (i <= name.size()) {
    const auto slash = name.find('/', i);
    const std::string piece =
        name.substr(i, slash == std::string::npos ? std::string::npos : slash - i);
    if (piece.empty())
      return false;
    const auto dash = piece.find('-');
    if (dash == std::string::npos) {
      if (!is_dn(piece) && !is_an(piece))
        return false;
    } else {
      const std::string left = piece.substr(0, dash);
      const std::string right = piece.substr(dash + 1);
      const bool data = is_dn(left) && is_dn(right);
      const bool addr = is_an(left) && is_an(right);
      if (!data && !addr)
        return false;
    }
    ++count;
    if (slash == std::string::npos)
      break;
    i = slash + 1;
  }
  return count > 0;
}

int hex_val(unsigned char c)
{
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

bool is_trap_word(const std::string& word, char size)
{
  if (size != 0 || word.size() < 2)
    return false;
  if (word[0] == '$') {
    if (word.size() != 5)
      return false;
    int value = 0;
    for (std::size_t i = 1; i < word.size(); ++i) {
      const int digit = hex_val(static_cast<unsigned char>(word[i]));
      if (digit < 0)
        return false;
      value = value * 16 + digit;
    }
    return value >= 0xA000 && value <= 0xAFFF;
  }
  if (word[0] != '_' || !is_letter(static_cast<unsigned char>(word[1])))
    return false;
  for (std::size_t i = 2; i < word.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(word[i]);
    if (!is_letter(c) && !is_digit(c))
      return false;
  }
  return true;
}

/* Atari ST Line-A. $A010 and a _Name stay unknown on that pin. */
bool linea_opcode(const std::string& word)
{
  if (word.size() != 5 || word[0] != '$')
    return false;
  int value = 0;
  for (std::size_t i = 1; i < word.size(); ++i) {
    const int digit = hex_val(static_cast<unsigned char>(word[i]));
    if (digit < 0)
      return false;
    value = value * 16 + digit;
  }
  return value >= 0xA000 && value <= 0xA00F;
}

bool parse_digits(const std::string& text, int base, long long& value)
{
  if (text.empty())
    return false;
  unsigned long long acc = 0;
  for (unsigned char c : text) {
    const int digit = base == 16 ? hex_val(c) : c - '0';
    if (digit < 0 || digit >= base)
      return false;
    acc = acc * static_cast<unsigned>(base) + static_cast<unsigned>(digit);
  }
  value = static_cast<long long>(acc);
  return true;
}

bool parse_literal(const std::string& raw, long long& value)
{
  std::string text = trim_copy(raw);
  if (text.empty())
    return false;
  int sign = 1;
  if (text[0] == '+' || text[0] == '-') {
    sign = text[0] == '-' ? -1 : 1;
    text = trim_copy(text.substr(1));
  }
  if (text.empty())
    return false;
  long long magnitude = 0;
  if (text[0] == '$') {
    if (!parse_digits(text.substr(1), 16, magnitude))
      return false;
  } else if (text[0] == '%') {
    if (!parse_digits(text.substr(1), 2, magnitude))
      return false;
  } else if (text[0] == '@') {
    if (!parse_digits(text.substr(1), 8, magnitude))
      return false;
  } else if ((text[0] == '\'' || text[0] == '"') && text.size() >= 3 && text.back() == text[0]) {
    const std::string body = text.substr(1, text.size() - 2);
    if (body.empty() || body.size() > 4)
      return false;
    magnitude = 0;
    for (unsigned char c : body)
      magnitude = (magnitude << 8) | c;
  } else if (!parse_digits(text, 10, magnitude)) {
    return false;
  }
  value = sign * magnitude;
  return true;
}

bool match_close(const std::string& text, std::size_t open, std::size_t& close)
{
  int depth = 0;
  bool quote = false;
  char which = 0;
  for (std::size_t i = open; i < text.size(); ++i) {
    const char ch = text[i];
    if (quote) {
      if (ch == which) {
        if (i + 1 < text.size() && text[i + 1] == which)
          ++i;
        else
          quote = false;
      }
      continue;
    }
    if (ch == '"' || ch == '\'') {
      quote = true;
      which = ch;
      continue;
    }
    if (ch == '(' || ch == '[')
      ++depth;
    else if (ch == ')' || ch == ']') {
      --depth;
      if (depth == 0) {
        close = i;
        return true;
      }
    }
  }
  return false;
}

std::vector<std::string> split_comma(const std::string& text)
{
  std::vector<std::string> out;
  std::string cur;
  int depth = 0;
  bool quote = false;
  char which = 0;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    if (quote) {
      cur.push_back(ch);
      if (ch == which) {
        if (i + 1 < text.size() && text[i + 1] == which) {
          cur.push_back(text[i + 1]);
          ++i;
        } else {
          quote = false;
        }
      }
      continue;
    }
    if (ch == '"' || ch == '\'') {
      quote = true;
      which = ch;
      cur.push_back(ch);
      continue;
    }
    if (ch == '(' || ch == '[')
      ++depth;
    if (ch == ')' || ch == ']')
      --depth;
    if (ch == ',' && depth == 0) {
      out.push_back(trim_copy(cur));
      cur.clear();
      continue;
    }
    cur.push_back(ch);
  }
  if (!cur.empty() || !out.empty())
    out.push_back(trim_copy(cur));
  if (out.size() == 1 && out[0].empty())
    return {};
  return out;
}

bool is_index(const std::string& part, bool& scaled)
{
  scaled = false;
  std::string name = part;
  const auto star = name.find('*');
  if (star != std::string::npos) {
    const std::string factor = name.substr(star + 1);
    if (factor != "1" && factor != "2" && factor != "4" && factor != "8")
      return false;
    scaled = true;
    name = name.substr(0, star);
  }
  if (name.size() > 2 && name[name.size() - 2] == '.') {
    const char sz = name.back();
    if (sz != 'W' && sz != 'L')
      return false;
    name = name.substr(0, name.size() - 2);
  }
  return is_dn(name) || is_an(name);
}

bool forced_long(const std::string& part)
{
  return part.size() >= 3 && part[part.size() - 2] == '.' && part.back() == 'L';
}

bool mentions_pc(const std::string& text)
{
  for (std::size_t i = 0; i + 1 < text.size(); ++i) {
    if (text[i] != 'P' || text[i + 1] != 'C')
      continue;
    const bool before = i == 0 || !is_word(static_cast<unsigned char>(text[i - 1]));
    const bool after = i + 2 >= text.size() || !is_word(static_cast<unsigned char>(text[i + 2]));
    if (before && after)
      return true;
  }
  return false;
}

Ea make(Kind kind)
{
  Ea ea;
  ea.kind = kind;
  return ea;
}

Ea from_parts(const std::vector<std::string>& parts)
{
  if (parts.empty())
    return make(Kind::Bad);
  if (parts.size() == 1) {
    if (is_an(parts[0]))
      return make(Kind::Ind);
    if (is_pc(parts[0]))
      return make(Kind::PcDisp);
    if (is_dn(parts[0]))
      return make(Kind::Bad);
    return make(Kind::Abs);
  }
  if (parts.size() == 2) {
    if (is_an(parts[1]))
      return make(forced_long(parts[0]) ? Kind::Scaled : Kind::Disp);
    if (is_pc(parts[1]))
      return make(forced_long(parts[0]) ? Kind::ScaledPc : Kind::PcDisp);
    bool scaled = false;
    if ((is_an(parts[0]) || is_pc(parts[0])) && is_index(parts[1], scaled)) {
      if (is_pc(parts[0]))
        return make(scaled ? Kind::ScaledPc : Kind::PcIndex);
      return make(scaled ? Kind::Scaled : Kind::Index);
    }
    return make(Kind::Bad);
  }
  if (parts.size() == 3) {
    bool scaled = false;
    if (!is_index(parts[2], scaled))
      return make(Kind::Bad);
    const bool wide = scaled || forced_long(parts[0]);
    if (is_pc(parts[1]))
      return make(wide ? Kind::ScaledPc : Kind::PcIndex);
    if (is_an(parts[1]))
      return make(wide ? Kind::Scaled : Kind::Index);
  }
  return make(Kind::Bad);
}

Ea classify(const std::string& raw_in)
{
  const std::string raw = trim_copy(raw_in);
  if (raw.empty())
    return make(Kind::Empty);
  if (raw[0] == '#') {
    const std::string expr = trim_copy(raw.substr(1));
    if (expr.empty())
      return make(Kind::Bad);
    Ea ea = make(Kind::Imm);
    ea.known = parse_literal(expr, ea.imm);
    return ea;
  }
  const std::string text = upper_copy(raw);
  if (text.size() >= 3 && text[0] == '-' && text[1] == '(') {
    std::size_t close = 0;
    if (!match_close(text, 1, close) || close + 1 != text.size())
      return make(Kind::Bad);
    const std::string inner = trim_copy(text.substr(2, close - 2));
    if (is_an(inner))
      return make(Kind::Pre);
    return make(Kind::Bad);
  }
  const auto open = text.find('(');
  if (open == std::string::npos) {
    if (is_dn(text))
      return make(Kind::Dn);
    if (is_an(text))
      return make(Kind::An);
    if (text == "SR")
      return make(Kind::Sr);
    if (text == "CCR")
      return make(Kind::Ccr);
    if (text == "USP")
      return make(Kind::Usp);
    return make(Kind::Abs);
  }
  std::size_t close = 0;
  if (!match_close(text, open, close))
    return make(Kind::Bad);
  const std::string suffix = text.substr(close + 1);
  if (!suffix.empty() && suffix != "+" && suffix != ".W" && suffix != ".L")
    return make(Kind::Bad);
  const std::string inner = text.substr(open + 1, close - open - 1);
  if (suffix == "+") {
    if (open == 0 && is_an(trim_copy(inner)))
      return make(Kind::Post);
    return make(Kind::Bad);
  }
  if (inner.find('[') != std::string::npos)
    return make(mentions_pc(inner) ? Kind::MemIndPc : Kind::MemInd);
  std::vector<std::string> parts = split_comma(inner);
  for (std::string& part : parts)
    part = trim_copy(part);
  if (open > 0) {
    const std::string base = trim_copy(text.substr(0, open));
    if (base.empty())
      return make(Kind::Bad);
    parts.insert(parts.begin(), base);
  }
  if (!suffix.empty() && parts.size() == 1 && !is_an(parts[0]) && !is_pc(parts[0]))
    return make(Kind::Abs);
  if (!suffix.empty())
    return make(Kind::Bad);
  return from_parts(parts);
}

unsigned kind_bit(Kind kind)
{
  switch (kind) {
    case Kind::Dn:
      return kDn;
    case Kind::An:
      return kAn;
    case Kind::Ind:
      return kInd;
    case Kind::Post:
      return kPost;
    case Kind::Pre:
      return kPre;
    case Kind::Disp:
      return kDisp;
    case Kind::Index:
      return kIndex;
    case Kind::Abs:
      return kAbs;
    case Kind::PcDisp:
    case Kind::PcIndex:
      return kPc;
    case Kind::Imm:
      return kImm;
    default:
      return 0;
  }
}

bool mode_ok(const Ea& ea, unsigned mask, unsigned extra, int cpu, char size, int line,
             std::vector<M68kNote>& notes)
{
  if (ea.kind == Kind::Bad || ea.kind == Kind::Empty) {
    add_note(notes, line, kMode);
    return false;
  }
  if (size == 'B' && ea.kind == Kind::An) {
    add_note(notes, line, kMode);
    return false;
  }
  if (ea.kind == Kind::Scaled || ea.kind == Kind::MemInd) {
    if (cpu < 2) {
      add_note(notes, line, k020);
      return false;
    }
    if ((mask & (kInd | kDisp | kIndex | kAbs | kPre | kPost)) == 0) {
      add_note(notes, line, kMode);
      return false;
    }
    return true;
  }
  if (ea.kind == Kind::ScaledPc || ea.kind == Kind::MemIndPc) {
    if (cpu < 2) {
      add_note(notes, line, k020);
      return false;
    }
    if ((mask & kPc) == 0) {
      add_note(notes, line, kMode);
      return false;
    }
    return true;
  }
  const unsigned bit = kind_bit(ea.kind);
  if (bit != 0 && (bit & mask) != 0)
    return true;
  if (bit != 0 && (bit & extra) != 0) {
    if (cpu < 2) {
      add_note(notes, line, k020);
      return false;
    }
    return true;
  }
  add_note(notes, line, kMode);
  return false;
}

std::vector<std::string> operands(const std::string& text)
{
  if (trim_copy(text).empty())
    return {};
  return split_comma(text);
}

bool want(std::size_t count, const std::vector<std::string>& ops, int line,
          std::vector<M68kNote>& notes)
{
  if (ops.size() == count)
    return true;
  add_note(notes, line, kMode);
  return false;
}

bool branch_target(const Ea& ea, int cpu, int line, std::vector<M68kNote>& notes)
{
  if (ea.kind == Kind::Abs || ea.kind == Kind::Disp || ea.kind == Kind::Index ||
      ea.kind == Kind::PcDisp || ea.kind == Kind::PcIndex)
    return true;
  if (ea.kind == Kind::Scaled || ea.kind == Kind::ScaledPc || ea.kind == Kind::MemInd ||
      ea.kind == Kind::MemIndPc) {
    if (cpu < 2)
      return fail(notes, line, k020);
    return true;
  }
  return fail(notes, line, kMode);
}

bool reg_pair(Kind left, Kind right)
{
  const bool data = left == Kind::Dn && right == Kind::Dn;
  const bool addr = left == Kind::An && right == Kind::An;
  return data || addr;
}

bool check_form(const Op& op, char size, const std::string& operand, int cpu, int line,
                std::vector<M68kNote>& notes)
{
  const std::vector<std::string> ops = operands(operand);
  switch (op.form) {
    case Form::None:
      return want(0, ops, line, notes);
    case Form::One:
      if (!want(1, ops, line, notes))
        return false;
      return mode_ok(classify(ops[0]), op.ea, op.extra, cpu, size, line, notes);
    case Form::Both: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      const Ea dst = classify(ops[1]);
      if (dst.kind == Kind::An) {
        if (size == 'B')
          return fail(notes, line, kSize);
        return mode_ok(src, kAll, 0, cpu, size, line, notes);
      }
      if (dst.kind == Kind::Dn) {
        if (size == 'B' && src.kind == Kind::An)
          return fail(notes, line, kMode);
        return mode_ok(src, kData | kAn, 0, cpu, size, line, notes);
      }
      if (src.kind == Kind::Dn)
        return mode_ok(dst, kMemAlt, 0, cpu, size, line, notes);
      return fail(notes, line, kMode);
    }
    case Form::Logic: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      const Ea dst = classify(ops[1]);
      if (dst.kind == Kind::Dn)
        return mode_ok(src, kData, 0, cpu, size, line, notes);
      if (src.kind == Kind::Dn)
        return mode_ok(dst, kMemAlt, 0, cpu, size, line, notes);
      return fail(notes, line, kMode);
    }
    case Form::Cmp: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      const Ea dst = classify(ops[1]);
      if (dst.kind == Kind::An) {
        if (size == 'B')
          return fail(notes, line, kSize);
        return mode_ok(src, kAll, 0, cpu, size, line, notes);
      }
      if (dst.kind != Kind::Dn)
        return fail(notes, line, kMode);
      if (size == 'B' && src.kind == Kind::An)
        return fail(notes, line, kMode);
      return mode_ok(src, kData | kAn, 0, cpu, size, line, notes);
    }
    case Form::DnEa: {
      if (!want(2, ops, line, notes))
        return false;
      if (classify(ops[0]).kind != Kind::Dn)
        return fail(notes, line, kMode);
      return mode_ok(classify(ops[1]), op.ea, op.extra, cpu, size, line, notes);
    }
    case Form::Adda: {
      if (!want(2, ops, line, notes))
        return false;
      if (classify(ops[1]).kind != Kind::An)
        return fail(notes, line, kMode);
      return mode_ok(classify(ops[0]), kAll, 0, cpu, size, line, notes);
    }
    case Form::Quick: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      if (src.kind != Kind::Imm)
        return fail(notes, line, kMode);
      if (!mode_ok(classify(ops[1]), op.ea, 0, cpu, size, line, notes))
        return false;
      if (src.known && (src.imm < 1 || src.imm > 8))
        return fail(notes, line, kRange);
      return true;
    }
    case Form::Moveq: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      if (src.kind != Kind::Imm || classify(ops[1]).kind != Kind::Dn)
        return fail(notes, line, kMode);
      if (src.known && (src.imm < -128 || src.imm > 255))
        return fail(notes, line, kRange);
      return true;
    }
    case Form::ImmEa:
    case Form::ImmCcr: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      const Ea dst = classify(ops[1]);
      if (src.kind != Kind::Imm)
        return fail(notes, line, kMode);
      if (dst.kind == Kind::Ccr || dst.kind == Kind::Sr) {
        if (op.form != Form::ImmCcr)
          return fail(notes, line, kMode);
        if (dst.kind == Kind::Ccr && size != 0 && size != 'B')
          return fail(notes, line, kSize);
        if (dst.kind == Kind::Sr && size != 0 && size != 'W')
          return fail(notes, line, kSize);
        return true;
      }
      return mode_ok(dst, op.ea, 0, cpu, size, line, notes);
    }
    case Form::Move: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      const Ea dst = classify(ops[1]);
      if (src.kind == Kind::Usp || dst.kind == Kind::Usp) {
        const Ea other = src.kind == Kind::Usp ? dst : src;
        if (other.kind != Kind::An)
          return fail(notes, line, kMode);
        if (size != 0 && size != 'L')
          return fail(notes, line, kSize);
        return true;
      }
      if (src.kind == Kind::Ccr) {
        if (cpu < 1)
          return fail(notes, line, k010);
        if (size != 0 && size != 'W')
          return fail(notes, line, kSize);
        return mode_ok(dst, kDataAlt, 0, cpu, size, line, notes);
      }
      if (dst.kind == Kind::Ccr || src.kind == Kind::Sr || dst.kind == Kind::Sr) {
        if (size != 0 && size != 'W')
          return fail(notes, line, kSize);
        if (dst.kind == Kind::Ccr || dst.kind == Kind::Sr)
          return mode_ok(src, kData, 0, cpu, size, line, notes);
        return mode_ok(dst, kDataAlt, 0, cpu, size, line, notes);
      }
      if (dst.kind == Kind::An) {
        if (size == 'B')
          return fail(notes, line, kSize);
        return mode_ok(src, kAll, 0, cpu, size, line, notes);
      }
      if (size == 'B' && src.kind == Kind::An)
        return fail(notes, line, kMode);
      if (!mode_ok(src, kAll, 0, cpu, size, line, notes))
        return false;
      return mode_ok(dst, kDataAlt, 0, cpu, size, line, notes);
    }
    case Form::Shift: {
      if (ops.size() == 1) {
        if (size != 0 && size != 'W')
          return fail(notes, line, kSize);
        return mode_ok(classify(ops[0]), kMemAlt, 0, cpu, size, line, notes);
      }
      if (!want(2, ops, line, notes))
        return false;
      const Ea count = classify(ops[0]);
      if (classify(ops[1]).kind != Kind::Dn)
        return fail(notes, line, kMode);
      if (count.kind == Kind::Imm) {
        if (count.known && (count.imm < 1 || count.imm > 8))
          return fail(notes, line, kRange);
        return true;
      }
      if (count.kind != Kind::Dn)
        return fail(notes, line, kMode);
      return true;
    }
    case Form::Bit: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea bit = classify(ops[0]);
      const Ea ea = classify(ops[1]);
      if (bit.kind != Kind::Dn && bit.kind != Kind::Imm)
        return fail(notes, line, kMode);
      if (!mode_ok(ea, op.ea, 0, cpu, size, line, notes))
        return false;
      if (bit.kind == Kind::Imm && bit.known) {
        const long long max = ea.kind == Kind::Dn ? 31 : 7;
        if (bit.imm < 0 || bit.imm > max)
          return fail(notes, line, kRange);
      }
      return true;
    }
    case Form::Branch:
      if (!want(1, ops, line, notes))
        return false;
      return branch_target(classify(ops[0]), cpu, line, notes);
    case Form::Dbcc: {
      if (!want(2, ops, line, notes))
        return false;
      if (classify(ops[0]).kind != Kind::Dn)
        return fail(notes, line, kMode);
      return branch_target(classify(ops[1]), cpu, line, notes);
    }
    case Form::Trap: {
      if (!want(1, ops, line, notes))
        return false;
      const Ea ea = classify(ops[0]);
      if (ea.kind != Kind::Imm)
        return fail(notes, line, kMode);
      if (ea.known && (ea.imm < 0 || ea.imm > 15))
        return fail(notes, line, kRange);
      return true;
    }
    case Form::Stop: {
      if (!want(1, ops, line, notes))
        return false;
      if (classify(ops[0]).kind != Kind::Imm)
        return fail(notes, line, kMode);
      return true;
    }
    case Form::Lea: {
      if (!want(2, ops, line, notes))
        return false;
      if (classify(ops[1]).kind != Kind::An)
        return fail(notes, line, kMode);
      return mode_ok(classify(ops[0]), kControl, 0, cpu, size, line, notes);
    }
    case Form::Link: {
      if (!want(2, ops, line, notes))
        return false;
      if (classify(ops[0]).kind != Kind::An || classify(ops[1]).kind != Kind::Imm)
        return fail(notes, line, kMode);
      return true;
    }
    case Form::Unlk: {
      if (!want(1, ops, line, notes))
        return false;
      if (classify(ops[0]).kind != Kind::An)
        return fail(notes, line, kMode);
      return true;
    }
    case Form::Exg: {
      if (!want(2, ops, line, notes))
        return false;
      if (!reg_pair(classify(ops[0]).kind, classify(ops[1]).kind) &&
          !(classify(ops[0]).kind == Kind::Dn && classify(ops[1]).kind == Kind::An) &&
          !(classify(ops[0]).kind == Kind::An && classify(ops[1]).kind == Kind::Dn))
        return fail(notes, line, kMode);
      return true;
    }
    case Form::Ext:
    case Form::Swap: {
      if (!want(1, ops, line, notes))
        return false;
      if (classify(ops[0]).kind != Kind::Dn)
        return fail(notes, line, kMode);
      return true;
    }
    case Form::Addx:
    case Form::Abcd: {
      if (!want(2, ops, line, notes))
        return false;
      const Kind left = classify(ops[0]).kind;
      const Kind right = classify(ops[1]).kind;
      if (reg_pair(left, right) || (left == Kind::Pre && right == Kind::Pre))
        return true;
      return fail(notes, line, kMode);
    }
    case Form::Cmpm: {
      if (!want(2, ops, line, notes))
        return false;
      if (classify(ops[0]).kind == Kind::Post && classify(ops[1]).kind == Kind::Post)
        return true;
      return fail(notes, line, kMode);
    }
    case Form::Movem: {
      if (!want(2, ops, line, notes))
        return false;
      const bool to_mem = is_reglist(upper_copy(ops[0])) && !is_reglist(upper_copy(ops[1]));
      const bool from_mem = is_reglist(upper_copy(ops[1])) && !is_reglist(upper_copy(ops[0]));
      if (to_mem)
        return mode_ok(classify(ops[1]), kMovemTo, 0, cpu, size, line, notes);
      if (from_mem)
        return mode_ok(classify(ops[0]), kMovemFrom, 0, cpu, size, line, notes);
      return fail(notes, line, kMode);
    }
    case Form::Movep: {
      if (!want(2, ops, line, notes))
        return false;
      const Ea src = classify(ops[0]);
      const Ea dst = classify(ops[1]);
      if ((src.kind == Kind::Dn && dst.kind == Kind::Disp) ||
          (dst.kind == Kind::Dn && src.kind == Kind::Disp))
        return true;
      return fail(notes, line, kMode);
    }
    case Form::Chk:
    case Form::Mul: {
      if (!want(2, ops, line, notes))
        return false;
      if (size == 'L' && ops[1].find(':') != std::string::npos)
        return mode_ok(classify(ops[0]), op.ea, 0, cpu, size, line, notes);
      if (classify(ops[1]).kind != Kind::Dn)
        return fail(notes, line, kMode);
      return mode_ok(classify(ops[0]), op.ea, 0, cpu, size, line, notes);
    }
  }
  return fail(notes, line, kMode);
}

unsigned size_bit(char size)
{
  if (size == 'B')
    return kSzB;
  if (size == 'W')
    return kSzW;
  if (size == 'L')
    return kSzL;
  if (size == 'S')
    return kSzS;
  return 0;
}

bool size_ok(const Op& op, char size, int cpu, int line, std::vector<M68kNote>& notes)
{
  if (size == 0)
    return true;
  const unsigned bit = size_bit(size);
  if (bit == 0)
    return fail(notes, line, kSize);
  if ((bit & op.sizes) != 0)
    return true;
  if ((bit & op.sizes020) != 0) {
    if (cpu < 2)
      return fail(notes, line, k020);
    return true;
  }
  return fail(notes, line, kSize);
}

void set_cpu(const std::string& token, int& cpu)
{
  if (token == "68000" || token == "MC68000")
    cpu = 0;
  else if (token == "68010" || token == "MC68010")
    cpu = 1;
  else if (token == "68020" || token == "MC68020" || token == "68030" || token == "MC68030" ||
           token == "68040" || token == "MC68040" || token == "CPU32")
    cpu = 2;
}

void apply_opt(const std::string& operand, int& cpu, int* peak)
{
  const std::string text = upper_copy(operand);
  for (std::size_t i = 0; i + 2 < text.size(); ++i) {
    const bool boundary = i == 0 || !is_word(static_cast<unsigned char>(text[i - 1]));
    if (!boundary || text[i] != 'P' || text[i + 1] != '=')
      continue;
    std::size_t j = i + 2;
    const std::size_t begin = j;
    while (j < text.size() && is_word(static_cast<unsigned char>(text[j])))
      ++j;
    set_cpu(text.substr(begin, j - begin), cpu);
    if (peak != nullptr && cpu > *peak)
      *peak = cpu;
    i = j;
  }
}

void apply_machine(const std::string& operand, int& cpu)
{
  std::size_t i = 0;
  const std::string word = upper_copy(read_word(operand, i));
  set_cpu(word, cpu);
}

struct Parsed {
  std::string label;
  std::string name;
  char size = 0;
  Word kind = Word::None;
  std::string operand;
  bool equate = false;
  bool blank = false;
};

Parsed parse_line(const std::string& input)
{
  Parsed parsed;
  const std::string text = trim_copy(strip_comment(input));
  if (text.empty() || text[0] == '*') {
    parsed.blank = true;
    return parsed;
  }
  std::size_t i = 0;
  const std::string first = read_word(text, i);
  if (first.empty()) {
    parsed.kind = Word::None;
    parsed.name = " ";
    return parsed;
  }
  const bool colon = i < text.size() && text[i] == ':';
  if (colon)
    ++i;
  const std::string rest = trim_copy(text.substr(i));
  std::string name;
  char size = 0;
  const Word kind = classify_word(first, name, size);
  if (kind != Word::None && !colon) {
    parsed.name = name;
    parsed.size = size;
    parsed.kind = kind;
    parsed.operand = rest;
    return parsed;
  }
  if (rest.empty() || rest[0] == '=') {
    parsed.blank = rest.empty();
    parsed.equate = !rest.empty();
    return parsed;
  }
  std::size_t at = 0;
  const std::string second = read_word(rest, at);
  std::string name2;
  char size2 = 0;
  const Word next = classify_word(second, name2, size2);
  if (next != Word::None) {
    parsed.label = upper_copy(first);
    parsed.name = name2;
    parsed.size = size2;
    parsed.kind = next;
    parsed.operand = trim_copy(rest.substr(at));
    return parsed;
  }
  parsed.name = name;
  parsed.size = size;
  parsed.kind = kind;
  parsed.operand = rest;
  return parsed;
}

bool is_a5_name(const std::vector<std::string>& names, const std::string& word)
{
  for (const std::string& name : names) {
    if (name == word)
      return true;
  }
  return false;
}

bool a5_form(const std::string& text, std::size_t i)
{
  skip_space(text, i);
  if (i >= text.size() || text[i] != '(')
    return false;
  ++i;
  skip_space(text, i);
  if (i + 1 >= text.size() || text[i] != 'A' || text[i + 1] != '5')
    return false;
  const std::size_t after = i + 2;
  return after >= text.size() || !is_word(static_cast<unsigned char>(text[after]));
}

void note_a5(const std::string& operand, const std::vector<std::string>& names, int line,
             std::vector<M68kNote>& notes)
{
  if (names.empty() || operand.empty())
    return;
  const std::string text = upper_copy(operand);
  bool bad = false;
  std::size_t i = 0;
  while (i < text.size()) {
    const char ch = text[i];
    if (ch == '"' || ch == '\'') {
      ++i;
      while (i < text.size()) {
        if (text[i] == ch) {
          if (i + 1 < text.size() && text[i + 1] == ch)
            i += 2;
          else {
            ++i;
            break;
          }
        } else {
          ++i;
        }
      }
      continue;
    }
    if (ch == '.' || is_word(static_cast<unsigned char>(ch))) {
      const std::size_t start = i;
      const std::string word = read_word(text, i);
      if (word.empty()) {
        ++i;
        continue;
      }
      if (is_a5_name(names, word) && !a5_form(text, i))
        bad = true;
      if (i == start)
        ++i;
      continue;
    }
    ++i;
  }
  if (bad)
    add_note(notes, line, kA5);
}

std::vector<std::string> a5_names(const std::string& text)
{
  std::vector<std::string> names;
  int depth = 0;
  std::size_t start = 0;
  while (start <= text.size()) {
    std::size_t stop = text.find('\n', start);
    if (stop == std::string::npos)
      stop = text.size();
    std::string line = text.substr(start, stop - start);
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const bool trailing = stop == text.size() && line.empty() && start != 0;
    if (!trailing) {
      const Parsed parsed = parse_line(line);
      if (depth > 0) {
        if (parsed.name == "MACRO")
          ++depth;
        else if (parsed.name == "ENDM" && depth > 0)
          --depth;
      } else if (parsed.name == "MACRO") {
        ++depth;
      } else if (parsed.kind == Word::Dir && parsed.name == "DS" && !parsed.label.empty()) {
        names.push_back(parsed.label);
      }
    }
    if (stop == text.size())
      break;
    start = stop + 1;
  }
  return names;
}

void read_cpu(const Parsed& parsed, int& cpu, int* peak)
{
  if (parsed.name == "OPT")
    apply_opt(parsed.operand, cpu, peak);
  else if (parsed.name == "MACHINE")
    apply_machine(parsed.operand, cpu);
  else
    set_cpu(parsed.name, cpu);
  if (peak != nullptr && cpu > *peak)
    *peak = cpu;
}

void check_line(const std::string& text, int& cpu, int floor, int& depth,
                std::vector<std::string>& macros, const std::vector<std::string>& a5, M68kPin pin,
                int line, std::vector<M68kNote>& notes)
{
  const Parsed parsed = parse_line(text);
  if (depth > 0) {
    if (parsed.name == "MACRO")
      ++depth;
    else if (parsed.name == "ENDM" && depth > 0)
      --depth;
    return;
  }
  if (parsed.blank || parsed.equate)
    return;
  if (parsed.kind == Word::Trap) {
    if (pin == M68kPin::Macintosh)
      return;
    if (pin == M68kPin::AtariSt && linea_opcode(parsed.name))
      return;
    add_note(notes, line, kUnknown);
    return;
  }
  if (parsed.kind == Word::Dir) {
    read_cpu(parsed, cpu, nullptr);
    if (cpu < floor)
      cpu = floor;
    if (parsed.name == "MACRO") {
      std::string macro = parsed.label;
      if (macro.empty()) {
        std::size_t at = 0;
        macro = upper_copy(read_word(parsed.operand, at));
      }
      if (!macro.empty())
        macros.push_back(macro);
      add_note(notes, line, kUnchecked);
      ++depth;
    }
    return;
  }
  if (parsed.kind == Word::Cpu010) {
    if (cpu < 1)
      add_note(notes, line, k010);
    if (pin == M68kPin::Macintosh)
      note_a5(parsed.operand, a5, line, notes);
    return;
  }
  if (parsed.kind == Word::Cpu020) {
    if (cpu < 2)
      add_note(notes, line, k020);
    if (pin == M68kPin::Macintosh)
      note_a5(parsed.operand, a5, line, notes);
    return;
  }
  if (parsed.kind != Word::Op) {
    if (is_macro_name(macros, parsed.name))
      add_note(notes, line, kUnchecked);
    else if (!parsed.name.empty())
      add_note(notes, line, kUnknown);
    return;
  }
  const Op* op = find_op(parsed.name);
  if (op == nullptr) {
    add_note(notes, line, kUnknown);
    return;
  }
  if (pin == M68kPin::Macintosh)
    note_a5(parsed.operand, a5, line, notes);
  if (!size_ok(*op, parsed.size, cpu, line, notes))
    return;
  check_form(*op, parsed.size, parsed.operand, cpu, line, notes);
}

void paint_range(std::vector<unsigned char>& styles, std::size_t begin, std::size_t end,
                 unsigned char style)
{
  if (end > styles.size())
    end = styles.size();
  for (std::size_t i = begin; i < end; ++i)
    styles[i] = style;
}

void paint_line(const std::string& text, std::size_t begin, std::size_t end,
                std::vector<unsigned char>& styles)
{
  std::size_t i = begin;
  while (i < end && is_space(static_cast<unsigned char>(text[i])))
    ++i;
  if (i >= end)
    return;
  if (text[i] == '*' || text[i] == ';') {
    paint_range(styles, i, end, kStyleComment);
    return;
  }
  while (i < end) {
    const unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch == ';') {
      paint_range(styles, i, end, kStyleComment);
      return;
    }
    if (ch == '"' || ch == '\'') {
      const std::size_t start = i++;
      const char which = text[start];
      while (i < end) {
        if (text[i] == which) {
          if (i + 1 < end && text[i + 1] == which)
            i += 2;
          else {
            ++i;
            break;
          }
        } else {
          ++i;
        }
      }
      paint_range(styles, start, i, kStyleString);
      continue;
    }
    if (ch == '$' || ch == '@' || ch == '%') {
      const int base = ch == '$' ? 16 : ch == '@' ? 8 : 2;
      std::size_t j = i + 1;
      while (j < end) {
        const int digit = base == 16 ? hex_val(static_cast<unsigned char>(text[j])) : text[j] - '0';
        if (digit < 0 || digit >= base)
          break;
        ++j;
      }
      if (j > i + 1) {
        paint_range(styles, i, j, kStyleNumber);
        i = j;
        continue;
      }
    }
    if (is_digit(ch)) {
      const std::size_t start = i++;
      while (i < end && is_digit(static_cast<unsigned char>(text[i])))
        ++i;
      paint_range(styles, start, i, kStyleNumber);
      continue;
    }
    if (ch == '.' || is_word(ch)) {
      const std::size_t start = i;
      const std::string word = read_word(text, i);
      std::string name;
      char size = 0;
      const Word kind = classify_word(word, name, size);
      if (kind == Word::Op || kind == Word::Cpu010 || kind == Word::Cpu020)
        paint_range(styles, start, i, kStyleKeyword);
      else if (kind == Word::Dir)
        paint_range(styles, start, i, kStylePreprocessor);
      if (i == start)
        ++i;
      continue;
    }
    ++i;
  }
}

int file_cpu(const std::string& text)
{
  int cpu = 0;
  int peak = 0;
  int depth = 0;
  std::size_t start = 0;
  while (start <= text.size()) {
    std::size_t stop = text.find('\n', start);
    if (stop == std::string::npos)
      stop = text.size();
    std::string line = text.substr(start, stop - start);
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const bool trailing = stop == text.size() && line.empty() && start != 0;
    if (!trailing) {
      const Parsed parsed = parse_line(line);
      if (depth > 0) {
        if (parsed.name == "MACRO")
          ++depth;
        else if (parsed.name == "ENDM" && depth > 0)
          --depth;
      } else if (!parsed.blank && !parsed.equate && parsed.kind == Word::Dir) {
        read_cpu(parsed, cpu, &peak);
        if (parsed.name == "MACRO")
          ++depth;
      }
    }
    if (stop == text.size())
      break;
    start = stop + 1;
  }
  return peak;
}

}  // namespace

std::vector<M68kNote> check_m68000(const std::string& text, M68kPin pin)
{
  std::vector<M68kNote> notes;
  std::vector<std::string> macros;
  const std::vector<std::string> a5 =
      pin == M68kPin::Macintosh ? a5_names(text) : std::vector<std::string>();
  const int floor = file_cpu(text);
  int cpu = floor;
  int depth = 0;
  std::size_t start = 0;
  int editor_line = 1;
  while (start <= text.size()) {
    std::size_t stop = text.find('\n', start);
    if (stop == std::string::npos)
      stop = text.size();
    std::string line = text.substr(start, stop - start);
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const bool trailing = stop == text.size() && line.empty() && start != 0;
    if (!trailing)
      check_line(line, cpu, floor, depth, macros, a5, pin, editor_line, notes);
    if (stop == text.size())
      break;
    start = stop + 1;
    ++editor_line;
  }
  return notes;
}

std::vector<unsigned char> highlight_m68000(const std::string& text)
{
  std::vector<unsigned char> styles(text.size(), kStyleDefault);
  std::size_t start = 0;
  while (start < text.size()) {
    std::size_t stop = text.find('\n', start);
    if (stop == std::string::npos)
      stop = text.size();
    paint_line(text, start, stop, styles);
    if (stop == text.size())
      break;
    start = stop + 1;
  }
  return styles;
}

}  // namespace codeit
