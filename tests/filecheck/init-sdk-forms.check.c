// RUN: { for t in arm64-apple-macos x86_64-apple-macos x86_64-linux-gnu aarch64-linux-gnu; do echo "== $t"; %subc --target=$t -fsyntax-only -pedantic %s 2>&1; echo "status=$?"; done; echo END; } | %filecheck %s

// The initializers of the macOS SDK's headers, as they read after preprocessing (comments kept):
// uuid/uuid.h's UUID_DEFINE, Mach's NDR_record (mach/arm/ndr_def.h, mach/i386/ndr_def.h),
// kern/kcdata.h's invalid iterator and AppleEXR.h's -1UL. Clang 18 accepts them without a
// diagnostic under -pedantic on the four targets.
// clang-format off

typedef unsigned char __darwin_uuid_t[16];
typedef __darwin_uuid_t uuid_t;
static const uuid_t UUID_NULL __attribute__ ((unused)) = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
_Static_assert(sizeof UUID_NULL == 16, "");

typedef struct {
	unsigned char mig_vers;
	unsigned char if_vers;
	unsigned char reserved1;
	unsigned char mig_encoding;
	unsigned char int_rep;
	unsigned char char_rep;
	unsigned char float_rep;
	unsigned char reserved2;
} NDR_record_t;
NDR_record_t NDR_record = {
	0,              /* mig_reserved */
	0,              /* mig_reserved */
	0,              /* mig_reserved */
	0,              /* NDR_PROTOCOL_2_0 */
	1,              /* NDR_INT_LITTLE_ENDIAN */
	0,              /* NDR_CHAR_ASCII */
	0,              /* NDR_FLOAT_IEEE */
	0,
};
_Static_assert(sizeof NDR_record == 8, "");

struct kcdata_item { unsigned type; unsigned size; unsigned long long flags; char data[]; };
typedef struct kcdata_item *kcdata_item_t;
typedef struct kcdata_iter { kcdata_item_t item; void *end; } kcdata_iter_t;
static const kcdata_iter_t kcdata_invalid_iter = { .item = ((void*)0), .end = ((void*)0) };

static const unsigned long axr_encoder_seek_end = -1UL;
_Static_assert(-1UL == 0xffffffffffffffff, "");

// CHECK: {{^}}== arm64-apple-macos{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== x86_64-apple-macos{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
