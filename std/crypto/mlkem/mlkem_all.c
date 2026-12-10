/* std/crypto/mlkem's C: mlkem-native (native/, vendored) built for
 * ML-KEM-512, 768 and 1024 in this one file, as its
 * examples/monolithic_build_multilevel does. Functions:
 * PQCP_MLKEM_NATIVE_MLKEM768_keypair_derand, ..._enc_derand, ..._dec (512,
 * 1024 the same). Only the deterministic API: randomness comes from
 * mlkem.c-l (the system's bytes). The portable C, no assembly. */
#define MLK_CONFIG_FILE "../mlkem_native_config.h"   /* (from src/common.h) */
#define MLK_CONFIG_MULTILEVEL_BUILD
#define MLK_CONFIG_NO_RANDOMIZED_API
#define MLK_CONFIG_INTERNAL_API_QUALIFIER static
#define MLK_CONFIG_MONOBUILD_KEEP_SHARED_HEADERS

#define MLK_CONFIG_MULTILEVEL_WITH_SHARED
#define MLK_CONFIG_PARAMETER_SET 512
#include "native/mlkem_native.c"
#undef MLK_CONFIG_PARAMETER_SET
#undef MLK_CONFIG_MULTILEVEL_WITH_SHARED

#define MLK_CONFIG_MULTILEVEL_NO_SHARED
#define MLK_CONFIG_PARAMETER_SET 768
#include "native/mlkem_native.c"
#undef MLK_CONFIG_PARAMETER_SET

#undef MLK_CONFIG_MONOBUILD_KEEP_SHARED_HEADERS
#define MLK_CONFIG_PARAMETER_SET 1024
#include "native/mlkem_native.c"
#undef MLK_CONFIG_PARAMETER_SET
#undef MLK_CONFIG_MULTILEVEL_NO_SHARED
