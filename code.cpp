#include <arm_neon.h>
#include <print>
#include <vector>
#include <span>
#include <chrono>

enum OpKind : uint8_t {
  UNKNOWN            = 0,
  EQL                = 0b00010000, // &= *= += -= <= >= |= ^= %= /= == !=
  SELF               = 0b00100000, // ++ -- && ** << >> || ??
  SELF_ASSIGN        = 0b01000000, // &&= **= <<= >>= ||= ??=
  STRICT_EQ          = 0b10000000, // === !==
  RIGHT_SHIFT_ASSIGN = 0b10000000, // >>> >>>=
};

enum KeywordKind : uint8_t {
  KEYWORD_BUCKET_0 = 0b00000001, // await, debugger, for, let, super, throw, var
  KEYWORD_BUCKET_1 = 0b00000010, // break, default, null, yield, void, while
  KEYWORD_BUCKET_2 = 0b00000100, // case, class, const, else, extends, false, implements, interface, package, private
  KEYWORD_BUCKET_3 = 0b00001000, // catch, �do, �if, �in, protected, static, switch
  KEYWORD_BUCKET_4 = 0b00010000, // continue, delete, enum, return, true, with
  KEYWORD_BUCKET_5 = 0b00100000, // export, import, try
  KEYWORD_BUCKET_6 = 0b01000000, // finally, new, public, this
  KEYWORD_BUCKET_7 = 0b10000000, // function, instanceof, typeof
};

enum TokenKind : uint8_t {
  // /!\ DO NOT REORDER, DELETE OR ALTERATE
  //     THIS SECTION. THESE SHOULD MATCH
  //     BYTEKIND.
  TOKEN_AMPERSAND = 2, // &
  TOKEN_STAR,          // *
  TOKEN_PLUS,          // +
  TOKEN_MINUS,         // -
  TOKEN_LEFT_ANGLE,    // <
  TOKEN_EQUAL,         // =
  TOKEN_RIGHT_ANGLE,   // >
  TOKEN_QUESTION_MARK, // ?
  TOKEN_PIPE,          // |
  TOKEN_SLASH,         // /
  TOKEN_BANG,          // !
  TOKEN_CARRET,        // ^
  TOKEN_PERCENT,       // %

  TOKEN_OPERATOR,

  TOKEN_AMPERSAND_EQUAL = OpKind::EQL + TokenKind::TOKEN_AMPERSAND, // &=
  TOKEN_STAR_EQUAL = OpKind::EQL + TokenKind::TOKEN_STAR, // *=
  TOKEN_PLUS_EQUAL = OpKind::EQL + TokenKind::TOKEN_PLUS, // +=
  TOKEN_MINUS_EQUAL = OpKind::EQL + TokenKind::TOKEN_MINUS,  // -=
  TOKEN_LEFT_ANGLE_EQUAL = OpKind::EQL + TokenKind::TOKEN_LEFT_ANGLE, // <=
  TOKEN_EQUAL_EQUAL = OpKind::STRICT_EQ + OpKind::EQL + TokenKind::TOKEN_EQUAL, // ==
  TOKEN_PIPE_EQUAL = OpKind::EQL + TokenKind::TOKEN_PIPE, // |=
  TOKEN_SLASH_EQUAL = OpKind::EQL + TokenKind::TOKEN_SLASH, // /=
  TOKEN_BANG_EQUAL = OpKind::STRICT_EQ + OpKind::EQL + TokenKind::TOKEN_BANG, // !=
  TOKEN_CARRET_EQUAL = OpKind::EQL + TokenKind::TOKEN_CARRET,  // ^=
  TOKEN_PERCENT_EQUAL = OpKind::EQL + TokenKind::TOKEN_PERCENT, // %=
  TOKEN_DOUBLE_QUOTE,  // "
  TOKEN_HASHTAG,       // #
  TOKEN_DOLLAR,        // $
  TOKEN_SINGLE_QUOTE,  // '
  TOKEN_LEFT_PAREN,    // (
  TOKEN_PLUS_PLUS = OpKind::SELF + TokenKind::TOKEN_PLUS, // ++
  TOKEN_MINUS_MINUS = OpKind::SELF + TokenKind::TOKEN_MINUS, // --
  TOKEN_RIGHT_PAREN,   // )
  TOKEN_COMMA,         // ,
  TOKEN_DOT,           // .
  TOKEN_COLON,         // :
  TOKEN_SEMICOLON,     // ;
  TOKEN_AT,            // @
  TOKEN_LEFT_SQUARE,   // [
  TOKEN_BACKSLASH,     // '\\'
  TOKEN_RIGHT_SQUARE,  // ]
  TOKEN_UNDERSCORE,    // _
  TOKEN_BACKTICK,      // `
  TOKEN_LEFT_BRACE,    // {
  TOKEN_RIGHT_BRACE,   // }
  TOKEN_TILDE,         // ~

  TOKEN_CONTROL,

  TOKEN_AMPERSAND_AMPERSAND = OpKind::SELF_ASSIGN + OpKind::SELF + TokenKind::TOKEN_AMPERSAND, // &&
  TOKEN_STAR_STAR = OpKind::SELF_ASSIGN + OpKind::SELF + TokenKind::TOKEN_STAR, // **
  TOKEN_LEFT_ANGLE_LEFT_ANGLE = OpKind::SELF_ASSIGN + OpKind::SELF + TokenKind::TOKEN_LEFT_ANGLE, // <<
  TOKEN_RIGHT_ANGLE_RIGHT_ANGLE = OpKind::RIGHT_SHIFT_ASSIGN + OpKind::SELF_ASSIGN + OpKind::SELF + TokenKind::TOKEN_RIGHT_ANGLE, // >>
  TOKEN_QUESTION_MARK_QUESTION_MARK = OpKind::SELF_ASSIGN + OpKind::SELF + TokenKind::TOKEN_QUESTION_MARK, // ??
  TOKEN_PIPE_PIPE = OpKind::SELF_ASSIGN + OpKind::SELF + TokenKind::TOKEN_PIPE, // ||
  TOKEN_AMPERSAND_AMPERSAND_EQUAL = OpKind::SELF_ASSIGN + TokenKind::TOKEN_AMPERSAND, // &&=
  TOKEN_STAR_STAR_EQUAL = OpKind::SELF_ASSIGN + TokenKind::TOKEN_STAR, // **=
  TOKEN_LEFT_ANGLE_LEFT_ANGLE_EQUAL = OpKind::SELF_ASSIGN + TokenKind::TOKEN_LEFT_ANGLE, // <<=
  TOKEN_EQUAL_EQUAL_EQUAL = OpKind::STRICT_EQ + TokenKind::TOKEN_EQUAL, // ===
  TOKEN_RIGHT_ANGLE_EQUAL = OpKind::EQL + TokenKind::TOKEN_RIGHT_ANGLE, // >=
  TOKEN_RIGHT_ANGLE_RIGHT_ANGLE_EQUAL = OpKind::RIGHT_SHIFT_ASSIGN + OpKind::SELF_ASSIGN + TokenKind::TOKEN_RIGHT_ANGLE, // >>=
  TOKEN_QUESTION_MARK_QUESTION_MARK_EQUAL = OpKind::SELF_ASSIGN + TokenKind::TOKEN_QUESTION_MARK, // ??=
  TOKEN_PIPE_PIPE_EQUAL = OpKind::SELF_ASSIGN + TokenKind::TOKEN_PIPE, // ||=
  TOKEN_BANG_EQUAL_EQUAL = OpKind::STRICT_EQ + TokenKind::TOKEN_BANG, // !==
  TOKEN_RIGHT_ANGLE_RIGHT_ANGLE_RIGHT_ANGLE = OpKind::RIGHT_SHIFT_ASSIGN + TokenKind::TOKEN_RIGHT_ANGLE, // >>>
  TOKEN_RIGHT_ANGLE_RIGHT_ANGLE_RIGHT_ANGLE_EQUAL = OpKind::RIGHT_SHIFT_ASSIGN + TokenKind::TOKEN_RIGHT_ANGLE, // >>>=

  TOKEN_NUMBER = 201,
  TOKEN_STR = 202,
  TOKEN_IDENTIFIER = 203,
  TOKEN_NEW,
  TOKEN_TRY,
  TOKEN_FUNCTION,
  TOKEN_WITH,
  TOKEN_TRUE,
  TOKEN_ELSE,
  TOKEN_BREAK,
  TOKEN_PACKAGE,
  TOKEN_EXTENDS,
  TOKEN_DELETE,
  TOKEN_PRIVATE,
  TOKEN_VOID,
  TOKEN_PROTECTED,
  TOKEN_YIELD,
  TOKEN_CASE,
  TOKEN_IMPLEMENTS,
  TOKEN_CLASS,
  TOKEN_DO,
  TOKEN_CONTINUE,
  TOKEN_THIS,
  TOKEN_AWAIT,
  TOKEN_IF,
  TOKEN_FINALLY,
  TOKEN_THROW,
  TOKEN_DEFAULT,
  TOKEN_EXPORT,
  TOKEN_IMPORT,
  TOKEN_SWITCH,
  TOKEN_TYPEOF,
  TOKEN_STATIC,
  TOKEN_NULL,
  TOKEN_WHILE,
  TOKEN_SUPER,
  TOKEN_VAR,
  TOKEN_CATCH,
  TOKEN_DEBUGGER,
  TOKEN_INTERFACE,
  TOKEN_RETURN,
  TOKEN_INSTANCEOF,
  TOKEN_IN,
  TOKEN_ENUM,
  TOKEN_FALSE,
  TOKEN_PUBLIC,
  TOKEN_LET,
  TOKEN_FOR,
  TOKEN_CONST,
};

enum ByteKind : uint8_t {
  // /!\ DO NOT REORDER, DELETE OR ALTERATE
  //     THIS SECTION. THESE ARE PURPOSEFULLY
  //     ORDERED FOR MULTI-CHAR OP CLASSIFICATION
  AMPERSAND = TokenKind::TOKEN_AMPERSAND,
  STAR = TokenKind::TOKEN_STAR,
  PLUS = TokenKind::TOKEN_PLUS,
  MINUS = TokenKind::TOKEN_MINUS,
  LEFT_ANGLE = TokenKind::TOKEN_LEFT_ANGLE,
  EQUAL = TokenKind::TOKEN_EQUAL,
  RIGHT_ANGLE = TokenKind::TOKEN_RIGHT_ANGLE,
  QUESTION_MARK = TokenKind::TOKEN_QUESTION_MARK,
  PIPE = TokenKind::TOKEN_PIPE,
  SLASH = TokenKind::TOKEN_SLASH,
  BANG = TokenKind::TOKEN_BANG,
  CARRET = TokenKind::TOKEN_CARRET,
  PERCENT = TokenKind::TOKEN_PERCENT,

  OPERATOR = TokenKind::TOKEN_OPERATOR, // THIS IS A MARKER. EVERYTHING LESS THAN THIS IS AN OPERATOR

  DOUBLE_QUOTE = TokenKind::TOKEN_DOUBLE_QUOTE,
  HASHTAG = TokenKind::TOKEN_HASHTAG,
  DOLLAR = TokenKind::TOKEN_DOLLAR,
  SINGLE_QUOTE = TokenKind::TOKEN_SINGLE_QUOTE,
  LEFT_PAREN = TokenKind::TOKEN_LEFT_PAREN,
  RIGHT_PAREN = TokenKind::TOKEN_RIGHT_PAREN,
  COMMA = TokenKind::TOKEN_COMMA,
  DOT = TokenKind::TOKEN_DOT,
  COLON = TokenKind::TOKEN_COLON,
  SEMICOLON = TokenKind::TOKEN_SEMICOLON,
  AT = TokenKind::TOKEN_AT,
  LEFT_SQUARE = TokenKind::TOKEN_LEFT_SQUARE,
  BACKSLASH = TokenKind::TOKEN_BACKSLASH,
  RIGHT_SQUARE = TokenKind::TOKEN_RIGHT_SQUARE,
  UNDERSCORE = TokenKind::TOKEN_UNDERSCORE,
  BACKTICK = TokenKind::TOKEN_BACKTICK,
  LEFT_BRACE = TokenKind::TOKEN_LEFT_BRACE,
  RIGHT_BRACE = TokenKind::TOKEN_RIGHT_BRACE,
  TILDE = TokenKind::TOKEN_TILDE,

  CONTROL = TokenKind::TOKEN_CONTROL, // THIS IS A MARKER. EVERYTHING LESS THAN THIS IS A CONTROL

  NON_PRINTABLE,
  SPACE,
  NEW_LINE,

  ALPHA = 64,
  ALPHA_A = 71,
  ALPHA_B,
  ALPHA_C,
  ALPHA_D,
  ALPHA_E,
  ALPHA_F,
  ALPHA_G,
  ALPHA_H,
  ALPHA_I,
  ALPHA_J,
  ALPHA_K,
  ALPHA_L,
  ALPHA_M,
  ALPHA_N,
  ALPHA_O,
  ALPHA_P,
  ALPHA_Q,
  ALPHA_R,
  ALPHA_S,
  ALPHA_T,
  ALPHA_U,
  ALPHA_V,
  ALPHA_W,
  ALPHA_X,
  ALPHA_Y,
  ALPHA_Z,
  DIGIT = 128,
  ALNUM = ALPHA + DIGIT,

  // /!\ DO NOT ADD ANY OTHER KIND THAT COULD
  //     HAVE THE 6th AND 7th BIT SET. IT WILL
  //     CONFLICT WITH THE ALPHA, DIGIT AND
  //     ALNUM KINDS.
  INVALID = 255,
};

uint64_t to_bitmask(const uint8x16x4_t a) {
  const uint8x16_t t0 = vsriq_n_u8(a.val[1], a.val[0], 1);
  const uint8x16_t t1 = vsriq_n_u8(a.val[3], a.val[2], 1);
  const uint8x16_t t2 = vsriq_n_u8(t1, t0, 2);
  const uint8x16_t t3 = vsriq_n_u8(t2, t2, 4);
  const uint8x8_t t4 = vshrn_n_u16(vreinterpretq_u16_u8(t3), 4);

  return vget_lane_u64(vreinterpret_u64_u8(t4), 0);
}

template <typename T, int AMOUNT>
constexpr uint8x16_t shift_right_by(const uint8x16_t vec, const uint8_t shift_in = 0) {
  static_assert(std::is_same<T, uint8_t>() ||
		std::is_same<T, uint32_t>() ||
		std::is_same<T, uint8x16_t>(),
		"Unsupported element type T for shift_right_by.");

  if constexpr (std::is_same<T, uint8_t>()) {
    return vshrq_n_u8(vec, AMOUNT);
  } else if constexpr (std::is_same<T, uint32_t>()) {
    return vshlq_n_u32(vreinterpretq_u32_u8(vec), 8 * AMOUNT);
  } else if constexpr (std::is_same<T, uint8x16_t>()) {
    const uint8x16_t pad_vec = vdupq_n_u8(shift_in);
    return vextq_u8(pad_vec, vec, 16 - AMOUNT);
  }
}

template <typename T, int AMOUNT>
constexpr uint8x16x4_t shift_right_by(const uint8x16x4_t vecs, const uint8_t shift_in = 0) {
  uint8x16x4_t res = vecs;

  if constexpr ((AMOUNT & 1) == 1) {
    const uint8x16_t shifted = shift_right_by<T, 1>(res.val[3], shift_in);

    res.val[3] = res.val[2];
    res.val[2] = res.val[1];
    res.val[1] = res.val[0];
    res.val[0] = shifted;
  }

  if constexpr ((AMOUNT & 2) == 2) {
    const uint8x16_t shifted = shift_right_by<T, 1>(res.val[3], shift_in);
    const uint8x16_t shifted2 = shift_right_by<T, 1>(res.val[2], shift_in);

    res.val[3] = res.val[1];
    res.val[2] = res.val[0];
    res.val[1] = shifted;
    res.val[0] = shifted2;
  }

  const int leftover_amount = AMOUNT >> 2;

  if constexpr (leftover_amount > 0) {
    res.val[0] = shift_right_by<T, leftover_amount>(res.val[0], shift_in);
    res.val[1] = shift_right_by<T, leftover_amount>(res.val[1], shift_in);
    res.val[2] = shift_right_by<T, leftover_amount>(res.val[2], shift_in);
    res.val[3] = shift_right_by<T, leftover_amount>(res.val[3], shift_in);
  }

  return res;
}

template <typename T, int AMOUNT>
constexpr uint8x16_t shift_left_by(const uint8x16_t vec, const uint8_t shift_in = 0) {
  static_assert(std::is_same<T, uint8_t>() ||
		std::is_same<T, uint32_t>() ||
		std::is_same<T, uint8x16_t>(),
		"Unsupported element type T for shift_left_by.");

  if constexpr (std::is_same<T, uint8_t>()) {
    return vshrq_n_u8(vec, AMOUNT);
  } else if constexpr (std::is_same<T, uint32_t>()) {
    return vshrq_n_u32(vreinterpretq_u32_u8(vec), 8 * AMOUNT);
  } else if constexpr (std::is_same<T, uint8x16_t>()) {
    const uint8x16_t pad_vec = vdupq_n_u8(shift_in);
    return vextq_u8(vec, pad_vec, AMOUNT);
  }
}

template <typename T, int AMOUNT>
constexpr uint8x16x4_t shift_left_by(const uint8x16x4_t vecs, const uint8_t shift_in = 0) {
  uint8x16x4_t res = vecs;

  if constexpr ((AMOUNT & 1) == 1) {
    const uint8x16_t shifted = shift_left_by<uint8x16_t, 1>(res.val[0], shift_in);

    res.val[0] = res.val[1];
    res.val[1] = res.val[2];
    res.val[2] = res.val[3];
    res.val[3] = shifted;
  }

  if constexpr ((AMOUNT & 2) == 2) {
    const uint8x16_t shifted = shift_left_by<uint8x16_t, 1>(res.val[0], shift_in);
    const uint8x16_t shifted2 = shift_left_by<uint8x16_t, 1>(res.val[1], shift_in);

    res.val[0] = res.val[2];
    res.val[1] = res.val[3];
    res.val[2] = shifted;
    res.val[3] = shifted2;
  }

  const int leftover_amount = AMOUNT >> 2;

  if constexpr (leftover_amount > 0) {
    res.val[0] = shift_left_by<uint8x16_t, leftover_amount>(res.val[0], shift_in);
    res.val[1] = shift_left_by<uint8x16_t, leftover_amount>(res.val[1], shift_in);
    res.val[2] = shift_left_by<uint8x16_t, leftover_amount>(res.val[2], shift_in);
    res.val[3] = shift_left_by<uint8x16_t, leftover_amount>(res.val[3], shift_in);
  }

  return res;
}

template<typename T>
auto classify(T s) -> T {
  static_assert(std::is_same<T, uint8x16x4_t>() ||
		std::is_same<T, uint8x16x2_t>() ||
		std::is_same<T, uint8x16_t>(),
		"Unsupported element type T for classify.");

  // 00 nul   01 soh   02 stx   03 etx   04 eot   05 enq   06 ack   07 bel
  // 08 bs    09 ht    0a nl    0b vt    0c np    0d cr    0e so    0f si
  // 10 dle   11 dc1   12 dc2   13 dc3   14 dc4   15 nak   16 syn   17 etb
  // 18 can   19 em    1a sub   1b esc   1c fs    1d gs    1e rs    1f us
  // 20 sp    21  !    22  "    23  #    24  $    25  %    26  &    27  '
  // 28  (    29  )    2a  *    2b  +    2c  ,    2d  -    2e  .    2f  /
  // 30  0    31  1    32  2    33  3    34  4    35  5    36  6    37  7
  // 38  8    39  9    3a  :    3b  ;    3c  <    3d  =    3e  >    3f  ?
  const uint8x16x4_t TBL_1 {{
      {ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::SPACE, ByteKind::NEW_LINE, ByteKind::SPACE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE},
      {ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE, ByteKind::NON_PRINTABLE},
      {ByteKind::SPACE, ByteKind::BANG, ByteKind::DOUBLE_QUOTE, ByteKind::HASHTAG, ByteKind::DOLLAR, ByteKind::PERCENT, ByteKind::AMPERSAND, ByteKind::SINGLE_QUOTE, ByteKind::LEFT_PAREN, ByteKind::RIGHT_PAREN, ByteKind::STAR, ByteKind::PLUS, ByteKind::COMMA, ByteKind::MINUS, ByteKind::DOT, ByteKind::SLASH},
      {ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::DIGIT, ByteKind::COLON, ByteKind::SEMICOLON, ByteKind::LEFT_ANGLE, ByteKind::EQUAL, ByteKind::RIGHT_ANGLE, ByteKind::QUESTION_MARK},
    }};

  // 40  @    41  A    42  B    43  C    44  D    45  E    46  F    47  G
  // 48  H    49  I    4a  J    4b  K    4c  L    4d  M    4e  N    4f  O
  // 50  P    51  Q    52  R    53  S    54  T    55  U    56  V    57  W
  // 58  X    59  Y    5a  Z    5b  [    5c  \    5d  ]    5e  ^    5f  _
  // 60  `    61  a    62  b    63  c    64  d    65  e    66  f    67  g
  // 68  h    69  i    6a  j    6b  k    6c  l    6d  m    6e  n    6f  o
  // 70  p    71  q    72  r    73  s    74  t    75  u    76  v    77  w
  // 78  x    79  y    7a  z    7b  {    7c  |    7d  }    7e  ~    7f del
  const uint8x16x4_t TBL_2 {{
      {ByteKind::AT, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA},
      {ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::ALPHA, ByteKind::LEFT_SQUARE, ByteKind::BACKSLASH, ByteKind::RIGHT_SQUARE, ByteKind::CARRET, ByteKind::UNDERSCORE},
      {ByteKind::BACKTICK, ByteKind::ALPHA_A, ByteKind::ALPHA, ByteKind::ALPHA_C, ByteKind::ALPHA_D, ByteKind::ALPHA_E, ByteKind::ALPHA_F, ByteKind::ALPHA_G, ByteKind::ALPHA_H, ByteKind::ALPHA_I, ByteKind::ALPHA, ByteKind::ALPHA_K, ByteKind::ALPHA_L, ByteKind::ALPHA_M, ByteKind::ALPHA_N, ByteKind::ALPHA_O},
      {ByteKind::ALPHA_P, ByteKind::ALPHA, ByteKind::ALPHA_R, ByteKind::ALPHA_S, ByteKind::ALPHA_T, ByteKind::ALPHA_U, ByteKind::ALPHA_V, ByteKind::ALPHA_W, ByteKind::ALPHA, ByteKind::ALPHA_Y, ByteKind::ALPHA, ByteKind::LEFT_BRACE, ByteKind::PIPE, ByteKind::RIGHT_BRACE, ByteKind::TILDE, ByteKind::NON_PRINTABLE},
    }};

  T classified;

  classified = {{
      vorrq_u8(vqtbl4q_u8(TBL_1, s.val[0]),
	       vqtbl4q_u8(TBL_2, vsubq_u8(s.val[0], vdupq_n_u8(0x40)))),
      vorrq_u8(vqtbl4q_u8(TBL_1, s.val[1]),
	       vqtbl4q_u8(TBL_2, vsubq_u8(s.val[1], vdupq_n_u8(0x40)))),
      vorrq_u8(vqtbl4q_u8(TBL_1, s.val[2]),
	       vqtbl4q_u8(TBL_2, vsubq_u8(s.val[2], vdupq_n_u8(0x40)))),
      vorrq_u8(vqtbl4q_u8(TBL_1, s.val[3]),
	       vqtbl4q_u8(TBL_2, vsubq_u8(s.val[3], vdupq_n_u8(0x40)))),
    }};

  return classified;
}

const int PREFIX_LEN = 3;
constexpr auto build_ttable() -> std::array<std::array<uint8_t, 16>, PREFIX_LEN * 2> {
  const std::vector<uint8_t> buckets[8] = {
    {0, 7, 17, 25, 34, 37, 41}, // await, debugger, for, let, super, throw, var
    {1, 8, 27, 45, 42, 43}, // break, default, null, yield, void, while
    {2, 4, 5, 11, 14, 15, 20, 24, 28, 29}, // case, class, const, else, extends, false, implements, interface, package, private
    {3, 10, 19, 22, 30, 33, 35}, // catch, �do, �if, �in, protected, static, switch
    {6, 9, 12, 33, 38, 44}, // continue, delete, enum, return, true, with
    {13, 21, 39}, // export, import, try
    {16, 26, 31, 36}, // finally, new, public, this
    {18, 23, 40}, // function, instanceof, typeof
  };
  const ByteKind lits[46][PREFIX_LEN] = {
    {ALPHA_A, ALPHA_I, ALPHA_T}, // await
    {ALPHA_E, ALPHA_A, ALPHA_K}, // break
    {ALPHA_A, ALPHA_S, ALPHA_E}, // case
    {ALPHA_T, ALPHA_C, ALPHA_H}, // catch
    {ALPHA_A, ALPHA_S, ALPHA_S}, // class
    {ALPHA_N, ALPHA_S, ALPHA_T}, // const
    {ALPHA_N, ALPHA_U, ALPHA_E}, // continue
    {ALPHA_G, ALPHA_E, ALPHA_R}, // debugger
    {ALPHA_U, ALPHA_L, ALPHA_T}, // default
    {ALPHA_E, ALPHA_T, ALPHA_E}, // delete
    {INVALID, ALPHA_D, ALPHA_O}, // *do
    {ALPHA_L, ALPHA_S, ALPHA_E}, // else
    {ALPHA_N, ALPHA_U, ALPHA_M}, // enum
    {ALPHA_O, ALPHA_R, ALPHA_T}, // export
    {ALPHA_N, ALPHA_D, ALPHA_S}, // extends
    {ALPHA_L, ALPHA_S, ALPHA_E}, // false
    {ALPHA_L, ALPHA_L, ALPHA_Y}, // finally
    {ALPHA_F, ALPHA_O, ALPHA_R}, // for
    {ALPHA_I, ALPHA_O, ALPHA_N}, // function
    {INVALID, ALPHA_I, ALPHA_F}, // *if
    {ALPHA_N, ALPHA_T, ALPHA_S}, // implements
    {ALPHA_O, ALPHA_R, ALPHA_T}, // import
    {INVALID, ALPHA_I, ALPHA_N}, // *in
    {ALPHA_E, ALPHA_O, ALPHA_F}, // instanceof
    {ALPHA_A, ALPHA_C, ALPHA_E}, // interface
    {ALPHA_L, ALPHA_E, ALPHA_T}, // let
    {ALPHA_N, ALPHA_E, ALPHA_W}, // new
    {ALPHA_U, ALPHA_L, ALPHA_L}, // null
    {ALPHA_A, ALPHA_G, ALPHA_E}, // package
    {ALPHA_A, ALPHA_T, ALPHA_E}, // private
    {ALPHA_T, ALPHA_E, ALPHA_D}, // protected
    {ALPHA_L, ALPHA_I, ALPHA_C}, // public
    {ALPHA_U, ALPHA_R, ALPHA_N}, // return
    {ALPHA_T, ALPHA_I, ALPHA_C}, // static
    {ALPHA_P, ALPHA_E, ALPHA_R}, // super
    {ALPHA_T, ALPHA_C, ALPHA_H}, // switch
    {ALPHA_H, ALPHA_I, ALPHA_S}, // this
    {ALPHA_R, ALPHA_O, ALPHA_W}, // throw
    {ALPHA_R, ALPHA_U, ALPHA_E}, // true
    {ALPHA_T, ALPHA_R, ALPHA_Y}, // try
    {ALPHA_E, ALPHA_O, ALPHA_F}, // typeof
    {ALPHA_V, ALPHA_A, ALPHA_R}, // var
    {ALPHA_O, ALPHA_I, ALPHA_D}, // void
    {ALPHA_I, ALPHA_L, ALPHA_E}, // while
    {ALPHA_I, ALPHA_T, ALPHA_H}, // with
    {ALPHA_E, ALPHA_L, ALPHA_D}, // yield
  };

  std::array<std::array<uint8_t, 16>, PREFIX_LEN * 2> ttable{};

  for (auto& row : ttable) {
    for (auto& byte : row) {
      byte = 0xFF;
    }
  }

  for (auto key = 0; key < 8; key++) {
    auto val = buckets[key];
    uint8_t mask = 0xFF & ~(1 << key);

    for (auto l : val) {
      for (int i = 0; i < PREFIX_LEN; i++) {
	      if ((uint8_t)lits[l][i] == INVALID) {
	        for (int j = 0; j < 16; j++) {
	          // TODO maybe we can skip some?
	          ttable[i*2][j] &= mask;
	          ttable[i*2 + 1][j] &= mask;
	        }
	        continue;
	      }

	      ttable[i*2][(((uint8_t)lits[l][i]) & 0xF0) >> 4] &= mask;
	      ttable[i*2 + 1][(((uint8_t)lits[l][i]) & 0x0F)] &= mask;
      }
    }
  }

  return ttable;
}

// auto select_runs(uint64_t runs, uint64_t markers) -> uint64_t {
//   uint64_t sum = runs + markers;
//   uint64_t changed = sum ^ runs;
//   return changed & runs;
// }
uint64_t select_runs(uint64_t mask, uint64_t selector) {
  uint64_t rev_mask = __builtin_bitreverse64(mask);
  uint64_t rev_selector = __builtin_bitreverse64(selector);
  uint64_t rev_res = (rev_mask + rev_selector ^ rev_mask) & rev_mask;
  return __builtin_bitreverse64(rev_res);
}

const int END_G_VALUES = 4 * 7; // 28
const int END_OFFSETS = 4 * 19; // 76
const int END_LEN = 4 * 31;     // 124

alignas(4) const uint8_t KEYWORD_DATA[] = {
    // a-z g values from cichelli minimal perfect hash
    1, 1, 9, 3, 0, 9, 44, 7, 1, 0, 0, 27, 3, 18, 6, 0, 0, 26, 1, 13, 33, 3, 25, 0, 5, 0, 0, 0,
    // offsets in SCS
    22, 129, 62, 8, 196, 38, 211, 80,
    199, 135, 73, 120, 149, 131, 188, 48,
    165, 103, 141, 10, 0, 61, 96, 4,
    123, 191, 105, 205, 29, 183, 69, 24,
    13, 58, 170, 157, 111, 17, 87, 87,
    41, 34, 175, 27, 45, 180, 0, 0,
    // lens in SCS
    3, 3, 8, 4, 4, 4, 5, 7,
    7, 6, 7, 4, 9, 5, 4, 10,
    5, 2, 8, 4, 5, 2, 7, 5,
    7, 6, 6, 6, 6, 6, 4, 5,
    5, 3, 5, 8, 9, 6, 10, 2,
    4, 5, 6, 3, 3, 5, 0, 0,
    // SCS
    97, 119, 97, 105, 116, 104, 114, 111, 119, 105, 116, 104, 105, 115, 117, 112, 101, 114, 101, 116, 117, 114, 110, 101, 119, 104, 105, 108, 101, 116, 121, 112, 101, 111, 102, 97, 108, 115, 101, 108, 115, 101, 110, 117, 109, 102, 111, 114, 105, 109, 112, 108, 101, 109, 101, 110, 116, 115, 118, 97, 114, 105, 102, 117, 110, 99, 116, 105, 111, 110, 117, 108, 108, 112, 114, 105, 118, 97, 116, 101, 112, 97, 99, 107, 97, 103, 101, 105, 110, 115, 116, 97, 110, 99, 101, 111, 102, 105, 110, 97, 108, 108, 121, 100, 111, 105, 109, 112, 111, 114, 116, 105, 110, 116, 101, 114, 102, 97, 99, 101, 118, 111, 105, 100, 101, 102, 97, 117, 108, 116, 114, 121, 105, 101, 108, 100, 101, 108, 101, 116, 101, 99, 111, 110, 116, 105, 110, 117, 101, 112, 114, 111, 116, 101, 99, 116, 101, 100, 101, 98, 117, 103, 103, 101, 114, 99, 108, 97, 115, 115, 99, 97, 116, 99, 104, 112, 117, 98, 108, 105, 99, 111, 110, 115, 116, 97, 116, 105, 99, 97, 115, 101, 120, 112, 111, 114, 116, 114, 117, 101, 120, 116, 101, 110, 100, 115, 119, 105, 116, 99, 104, 98, 114, 101, 97, 107
  };

int get_cichelli_hash(std::span<char> s, int table_size) {
  int len = static_cast<int>(s.size());
  char first = s.front() - 'a';
  char mid = s[len / 2] - 'a';
  char last = s.back() -'a';

  // h(w) = (length + g(first) + g(middle) + g(last)) % n
  return (len + KEYWORD_DATA[first] + KEYWORD_DATA[mid] + KEYWORD_DATA[last]) % table_size;
}

auto is_keyword(const std::span<char> s) -> std::pair<int, bool> {
  if (s.size() < 2 || s.size() > 10) return {-1, false};

  int h = get_cichelli_hash(s, 46);

  if (h < 0 || h >= 46) return {-1, false};

  uint8_t offset = KEYWORD_DATA[h + END_G_VALUES];
  uint8_t len = KEYWORD_DATA[h + END_OFFSETS];
  return {h, memcmp(KEYWORD_DATA + END_LEN + offset, s.data(), len) == 0};
}

__attribute__((always_inline))
auto update_keywords(const std::span<char, 64> s, const uint8x16x4_t classified, uint64_t id_mask, uint64_t end_mask, uint8x16x4_t& kinds) -> void {
  constexpr auto raw_ttable = build_ttable();

  const uint8x16x4_t his {{
      vshrq_n_u8(vandq_u8(classified.val[0], vdupq_n_u8(0xF0)), 4),
      vshrq_n_u8(vandq_u8(classified.val[1], vdupq_n_u8(0xF0)), 4),
      vshrq_n_u8(vandq_u8(classified.val[2], vdupq_n_u8(0xF0)), 4),
      vshrq_n_u8(vandq_u8(classified.val[3], vdupq_n_u8(0xF0)), 4)
    }};

  uint8x16_t ttable_hi = vld1q_u8(raw_ttable[0].data());
  uint8x16x4_t h_hi {{
      vqtbl1q_u8(ttable_hi, his.val[0]),
      vqtbl1q_u8(ttable_hi, his.val[1]),
      vqtbl1q_u8(ttable_hi, his.val[2]),
      vqtbl1q_u8(ttable_hi, his.val[3]),
  }};
  const uint8x16x4_t sh1 = shift_right_by<uint8x16_t, 2>(h_hi, 0xFF);

  ttable_hi = vld1q_u8(raw_ttable[2].data());
  h_hi = {{
      vqtbl1q_u8(ttable_hi, his.val[0]),
      vqtbl1q_u8(ttable_hi, his.val[1]),
      vqtbl1q_u8(ttable_hi, his.val[2]),
      vqtbl1q_u8(ttable_hi, his.val[3]),
  }};
  const uint8x16x4_t sh2 = shift_right_by<uint8x16_t, 1>(h_hi, 0xFF);

  ttable_hi = vld1q_u8(raw_ttable[4].data());
  h_hi = {{
      vqtbl1q_u8(ttable_hi, his.val[0]),
      vqtbl1q_u8(ttable_hi, his.val[1]),
      vqtbl1q_u8(ttable_hi, his.val[2]),
      vqtbl1q_u8(ttable_hi, his.val[3]),
  }};

  const uint8x16x4_t sh3 {{
      vorrq_u8(vorrq_u8(sh1.val[0], sh2.val[0]), h_hi.val[0]),
      vorrq_u8(vorrq_u8(sh1.val[1], sh2.val[1]), h_hi.val[1]),
      vorrq_u8(vorrq_u8(sh1.val[2], sh2.val[2]), h_hi.val[2]),
      vorrq_u8(vorrq_u8(sh1.val[3], sh2.val[3]), h_hi.val[3]),
  }};

  const uint8x16x4_t los {{
      vandq_u8(classified.val[0], vdupq_n_u8(0x0F)),
      vandq_u8(classified.val[1], vdupq_n_u8(0x0F)),
      vandq_u8(classified.val[2], vdupq_n_u8(0x0F)),
      vandq_u8(classified.val[3], vdupq_n_u8(0x0F))
    }};

  uint8x16_t ttable_lo = vld1q_u8(raw_ttable[1].data());
  uint8x16x4_t h_lo {{
      vqtbl1q_u8(ttable_lo, los.val[0]),
      vqtbl1q_u8(ttable_lo, los.val[1]),
      vqtbl1q_u8(ttable_lo, los.val[2]),
      vqtbl1q_u8(ttable_lo, los.val[3]),
  }};
  const uint8x16x4_t sl1 = shift_right_by<uint8x16_t, 2>(h_lo, 0xFF);

  ttable_lo = vld1q_u8(raw_ttable[3].data());
  h_lo = {{
      vqtbl1q_u8(ttable_lo, los.val[0]),
      vqtbl1q_u8(ttable_lo, los.val[1]),
      vqtbl1q_u8(ttable_lo, los.val[2]),
      vqtbl1q_u8(ttable_lo, los.val[3]),
  }};
  const uint8x16x4_t sl2 = shift_right_by<uint8x16_t, 1>(h_lo, 0xFF);

  ttable_lo = vld1q_u8(raw_ttable[5].data());
  h_lo = {{
      vqtbl1q_u8(ttable_lo, los.val[0]),
      vqtbl1q_u8(ttable_lo, los.val[1]),
      vqtbl1q_u8(ttable_lo, los.val[2]),
      vqtbl1q_u8(ttable_lo, los.val[3]),
  }};

  const uint8x16x4_t sl3 {{
      vorrq_u8(vorrq_u8(sl1.val[0], sl2.val[0]), h_lo.val[0]),
      vorrq_u8(vorrq_u8(sl1.val[1], sl2.val[1]), h_lo.val[1]),
      vorrq_u8(vorrq_u8(sl1.val[2], sl2.val[2]), h_lo.val[2]),
      vorrq_u8(vorrq_u8(sl1.val[3], sl2.val[3]), h_lo.val[3]),
  }};

  const uint8x16x4_t group_val {{
      vorrq_u8(sh3.val[0], sl3.val[0]),
      vorrq_u8(sh3.val[1], sl3.val[1]),
      vorrq_u8(sh3.val[2], sl3.val[2]),
      vorrq_u8(sh3.val[3], sl3.val[3]),
  }};

  const uint8x16x4_t potential_keyword {{
      vmvnq_u8(vceqzq_u8(vandq_u8(vmvnq_u8(group_val.val[0]), kinds.val[0]))),
      vmvnq_u8(vceqzq_u8(vandq_u8(vmvnq_u8(group_val.val[1]), kinds.val[1]))),
      vmvnq_u8(vceqzq_u8(vandq_u8(vmvnq_u8(group_val.val[2]), kinds.val[2]))),
      vmvnq_u8(vceqzq_u8(vandq_u8(vmvnq_u8(group_val.val[3]), kinds.val[3]))),
  }};

  uint64_t pk = to_bitmask(potential_keyword) & end_mask;
  uint64_t tmp = select_runs(id_mask, pk);

  while (tmp) {
    auto t = tmp & -tmp;
    auto zeroes = __builtin_ctzl(t);
    auto len = __builtin_ctzl(~(tmp >> zeroes));
    auto to_clear = ((1l << len) - 1l) << zeroes;
    auto [h, is] = is_keyword(std::span(s.data() + zeroes, len));

    kinds.val[(zeroes + len - 1) % 4][(zeroes + len - 1) / 4] = is ? TOKEN_IDENTIFIER + 1 + h : TOKEN_IDENTIFIER;
    std::println("{} ({}): {} - {}", std::span(s.data() + zeroes, len), len, is, TOKEN_IDENTIFIER + 1 + h);
    tmp &= ~to_clear;
  }
}

auto identifiers_numbers_controls(const std::span<char, 64> s, const uint8x16x4_t classified) -> std::tuple<uint64_t, uint64_t, uint8x16x4_t> {
  const uint8x16x4_t classified_shl1 = shift_left_by<uint8x16_t, 1>(classified);
  const auto is_identifier = [](const uint8x16_t a) -> uint8x16_t {
    // TODO add _, \u0000, \u{000000}
    const uint8x16_t alnum = vtstq_u8(a, vdupq_n_u8(ByteKind::ALNUM));
    return alnum;
  };
  const auto is_number = [](const uint8x16_t a, const uint8x16_t a_shl1) -> uint8x16_t {
    // TODO add _, n, 0b, 0B, 0o, 0O, 0x, 0X, e, e-, e+, -, +
    const uint8x16_t digit = vceqq_u8(a, vdupq_n_u8(ByteKind::DIGIT));
    const uint8x16_t dots = vandq_u8(vceqq_u8(a, vdupq_n_u8(ByteKind::DOT)), vceqq_u8(a_shl1, vdupq_n_u8(ByteKind::DIGIT)));
    return vorrq_u8(digit, dots);
  };
  const auto is_control = [](const uint8x16_t a, const uint8x16_t id, const uint8x16_t nb) -> uint8x16_t {
    return vandq_u8(vandq_u8(vcltq_u8(a, vdupq_n_u8(ByteKind::CONTROL)), vcgtq_u8(a, vdupq_n_u8(ByteKind::OPERATOR))), vandq_u8(vmvnq_u8(id), vmvnq_u8(nb)));
  };

  // FIX number and identifier are not 100% correct right now.
  //     a change in another algorithm made this incorrect.
  uint8x16x4_t number_mask {{
      is_number(classified.val[0], classified_shl1.val[0]),
      is_number(classified.val[1], classified_shl1.val[1]),
      is_number(classified.val[2], classified_shl1.val[2]),
      is_number(classified.val[3], classified_shl1.val[3]),
    }};
  const uint64_t nb_mask = to_bitmask(number_mask);

  uint8x16x4_t identifier_mask {{
      is_identifier(classified.val[0]),
      is_identifier(classified.val[1]),
      is_identifier(classified.val[2]),
      is_identifier(classified.val[3]),
    }};
  const uint64_t id_mask = to_bitmask(identifier_mask);

  const uint8x16x4_t control_mask {{
      is_control(classified.val[0], identifier_mask.val[0], number_mask.val[0]),
      is_control(classified.val[1], identifier_mask.val[1], number_mask.val[1]),
      is_control(classified.val[2], identifier_mask.val[2], number_mask.val[2]),
      is_control(classified.val[3], identifier_mask.val[3], number_mask.val[3]),
    }};

  const uint8x16x4_t combined_mask {{
      vorrq_u8(number_mask.val[0], identifier_mask.val[0]),
      vorrq_u8(number_mask.val[1], identifier_mask.val[1]),
      vorrq_u8(number_mask.val[2], identifier_mask.val[2]),
      vorrq_u8(number_mask.val[3], identifier_mask.val[3]),
    }};
  const uint8x16x4_t not_combined {{
      vmvnq_u8(combined_mask.val[0]),
      vmvnq_u8(combined_mask.val[1]),
      vmvnq_u8(combined_mask.val[2]),
      vmvnq_u8(combined_mask.val[3]),
    }};

  const uint8x16x4_t shifted_right = shift_right_by<uint8x16_t, 1>(not_combined, 255);
  const uint8x16x4_t shifted_left = shift_left_by<uint8x16_t, 1>(not_combined, 255);

  const uint8x16x4_t starts {{
      vorrq_u8(vandq_u8(shifted_right.val[0], combined_mask.val[0]), control_mask.val[0]),
      vorrq_u8(vandq_u8(shifted_right.val[1], combined_mask.val[1]), control_mask.val[1]),
      vorrq_u8(vandq_u8(shifted_right.val[2], combined_mask.val[2]), control_mask.val[2]),
      vorrq_u8(vandq_u8(shifted_right.val[3], combined_mask.val[3]), control_mask.val[3]),
    }};
  const uint64_t start_mask = to_bitmask(starts);

  const uint8x16x4_t ends {{
      vorrq_u8(vandq_u8(shifted_left.val[0], combined_mask.val[0]), control_mask.val[0]),
      vorrq_u8(vandq_u8(shifted_left.val[1], combined_mask.val[1]), control_mask.val[1]),
      vorrq_u8(vandq_u8(shifted_left.val[2], combined_mask.val[2]), control_mask.val[2]),
      vorrq_u8(vandq_u8(shifted_left.val[3], combined_mask.val[3]), control_mask.val[3]),
    }};
  const uint64_t end_mask = to_bitmask(ends);

  const uint8x16x4_t kinds_nb {{
      vandq_u8(vandq_u8(ends.val[0], number_mask.val[0]), vdupq_n_u8(TOKEN_NUMBER)),
      vandq_u8(vandq_u8(ends.val[1], number_mask.val[1]), vdupq_n_u8(TOKEN_NUMBER)),
      vandq_u8(vandq_u8(ends.val[2], number_mask.val[2]), vdupq_n_u8(TOKEN_NUMBER)),
      vandq_u8(vandq_u8(ends.val[3], number_mask.val[3]), vdupq_n_u8(TOKEN_NUMBER)),
    }};
  const uint8x16x4_t kinds_id {{
      vandq_u8(vandq_u8(identifier_mask.val[0], vmvnq_u8(number_mask.val[0])), vdupq_n_u8(TOKEN_IDENTIFIER)),
      vandq_u8(vandq_u8(identifier_mask.val[1], vmvnq_u8(number_mask.val[1])), vdupq_n_u8(TOKEN_IDENTIFIER)),
      vandq_u8(vandq_u8(identifier_mask.val[2], vmvnq_u8(number_mask.val[2])), vdupq_n_u8(TOKEN_IDENTIFIER)),
      vandq_u8(vandq_u8(identifier_mask.val[3], vmvnq_u8(number_mask.val[3])), vdupq_n_u8(TOKEN_IDENTIFIER)),
    }};
  const uint8x16x4_t kinds_control {{
      vandq_u8(control_mask.val[0], classified.val[0]),
      vandq_u8(control_mask.val[1], classified.val[1]),
      vandq_u8(control_mask.val[2], classified.val[2]),
      vandq_u8(control_mask.val[3], classified.val[3]),
    }};

  uint8x16x4_t kinds {{
      vorrq_u8(vorrq_u8(kinds_id.val[0], kinds_nb.val[0]), kinds_control.val[0]),
      vorrq_u8(vorrq_u8(kinds_id.val[1], kinds_nb.val[1]), kinds_control.val[1]),
      vorrq_u8(vorrq_u8(kinds_id.val[2], kinds_nb.val[2]), kinds_control.val[2]),
      vorrq_u8(vorrq_u8(kinds_id.val[3], kinds_nb.val[3]), kinds_control.val[3]),
    }};

  update_keywords(s, classified, id_mask, end_mask, kinds);
  return {start_mask, end_mask, kinds};
}


auto main() -> int {
  //std::string s = "for (let j = 0; j < arr.length; ++j) { arr[j] >>>= arr[j] * 2 + Math.sin(j); }";
  std::string r = "function f0o(a, b) { return a * b + Math.sqrt(a + b); } let arr = ";
  std::span<char, 64> s(r);

  const int N = 1;
  const uint8x16x4_t a = vld4q_u8((const uint8_t *)s.data());
  const uint8x16x4_t h = classify(a);
  
  double sum = 0;
  for (int i = 0; i < N; i++) {
    auto start = std::chrono::high_resolution_clock::now();
    auto [inc_s, inc_e, inc_k] = identifiers_numbers_controls(s, h);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;

    const uint8x16x4_t T = inc_k;
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 16; j++) {
	      std::print("{} ", T.val[i][j]);
      }
      std::println();
    }
    sum += duration.count();
  }

  std::println("mean time: {}", sum / N);

  return 0;
}
