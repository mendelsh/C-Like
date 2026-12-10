/* std/crypto/mldsa's C: mldsa-native (native/, vendored) built for
 * ML-DSA-44, 65 and 87 in this one file, as its
 * examples/monolithic_build_multilevel does. Functions:
 * PQCP_MLDSA_NATIVE_MLDSA65_keypair_internal, ..._signature_internal,
 * ..._verify (44, 87 the same). No randomized API: randomness comes from
 * mldsa.c-l (the system's bytes). The portable C, no assembly. */
#define MLD_CONFIG_FILE "../mldsa_native_config.h"   /* (from src/common.h) */
#define MLD_CONFIG_MULTILEVEL_BUILD
#define MLD_CONFIG_NO_RANDOMIZED_API
#define MLD_CONFIG_INTERNAL_API_QUALIFIER static
#define MLD_CONFIG_MONOBUILD_KEEP_SHARED_HEADERS

#define MLD_CONFIG_MULTILEVEL_WITH_SHARED
#define MLD_CONFIG_PARAMETER_SET 44
#include "native/mldsa_native.c"
#undef MLD_CONFIG_PARAMETER_SET
#undef MLD_CONFIG_MULTILEVEL_WITH_SHARED

#define MLD_CONFIG_MULTILEVEL_NO_SHARED
#define MLD_CONFIG_PARAMETER_SET 65
#include "native/mldsa_native.c"
#undef MLD_CONFIG_PARAMETER_SET

#undef MLD_CONFIG_MONOBUILD_KEEP_SHARED_HEADERS
#define MLD_CONFIG_PARAMETER_SET 87
#include "native/mldsa_native.c"
#undef MLD_CONFIG_PARAMETER_SET
#undef MLD_CONFIG_MULTILEVEL_NO_SHARED
