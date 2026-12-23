from pathlib import Path

# The derived core properties for unicode is downloaded from
# https://www.unicode.org/Public/UCD/latest/ucd/DerivedCoreProperties.txt

CURRENT_DIR = Path.cwd()
DERIVED_CORE_PROPERTIES_FILE = "{}/DerivedCoreProperties.txt".format(CURRENT_DIR)

properties = {
    "XID_Start": [],
    "XID_Continue": [],
}

with open(DERIVED_CORE_PROPERTIES_FILE, "rt") as f:
    for line in f:
        line = line.split("#", 1)[0].strip()
        if not line:
            continue

        fields = [field.strip() for field in line.split(";")]
        codepoints, property_name = fields[:2]

        if property_name not in ("XID_Start", "XID_Continue"):
            continue

        bounds = codepoints.split("..")
        start = int(bounds[0], 16)
        end = int(bounds[-1], 16)
        properties[property_name].append((start, end))

unicode_tables = Path(DERIVED_CORE_PROPERTIES_FILE).parent / "unicode_tables.h"

UNICODE_TABLES_HEADER = """\
/* Generated from DerivedCoreProperties.txt. DO NOT MODIFY MANUALLY. */
#ifndef MUCC_UNICODE_TABLES_H
#define MUCC_UNICODE_TABLES_H

#include <stdint.h>

typedef struct {
  uint32_t first;
  uint32_t last;
} UnicodeRange;

"""

UNICODE_TABLES_FOOTER = """
#endif /* MUCC_UNICODE_TABLES_H */
"""

with unicode_tables.open("w", encoding="utf-8", newline="\n") as f:
    f.write(UNICODE_TABLES_HEADER)
    for property_name, ranges in properties.items():
        array_name = "{}_ranges".format(property_name.lower())

        f.write("static const UnicodeRange {}[] = {{\n".format(array_name))

        for start, end in sorted(ranges):
            f.write("  {{0x{:06x}, 0x{:06x}}},\n".format(start, end))

        f.write("};\n\n")

    f.write(UNICODE_TABLES_FOOTER)
