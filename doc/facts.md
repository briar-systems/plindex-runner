# Language facts and source measurements

Run `plindex_runner facts <root>` on a stationary data checkout. The command uses the same [discovery](discovery.md) snapshot as `discover`. It neither executes submissions nor fetches citations. It validates the checkout before printing a table.

## Profiles

Schema 2 requires exactly `schema` (integer `2`), `name`, `version`, `extension` and `facts`. The first two text fields must be nonblank. The extension uses lowercase ASCII letters and digits without a dot. `facts` is an object keyed by lower snake case IDs. Each answer contains exactly `value` and `evidence`, for example:

```json
{
  "schema": 2,
  "name": "Example",
  "version": "1",
  "extension": "ex",
  "facts": {
    "borrow_checker": {"value": false, "evidence": "https://example.org/reference"}
  }
}
```

Discovery reads `doc/facts.schema.json` once from the data checkout when it encounters the first schema 2 profile. Neither `doc` nor the schema file may be a symbolic link. The public schema describes the `facts` object. For each question the runner reads `properties.<id>.properties.value`, not a general JSON Schema program. Supported shapes are:

- `type: boolean` for JSON `true` or `false`.
- `type: integer` with `minimum: 0` and an inclusive integer `maximum` up to 2147483647. Fractions and exponents are not integer tokens.
- `type: string` with a nonempty `enum` of distinct strings. Answers must match a decoded member exactly.

Validation rejects duplicate keys after JSON decoding, unknown IDs, extra or missing answer fields and invalid HTTPS citations. Enum labels and evidence cannot contain controls or line separators. Omit a question to leave it unknown. Neither `false` nor `0` means unknown. Schema 1 profiles still use the original claims validator and need no registry. Their support levels are not converted to typed answers.

## TSV

The columns are `language`, `feature`, `type`, `value`, `evidence`. Languages appear in directory ID order. Within each language the supplied answers appear in decoded ID order with type `boolean`, `integer` or `enum` and the decoded HTTPS citation. Missing answers have no row.

Five integer measurements follow for every language, including schema 1. Their evidence is the source directory relative to the checkout. These describe coverage and file contents, not quality, speed or scores.

| Feature | Count across all submitted goals |
| --- | --- |
| `measured.implementations` | Source files, one per implementation |
| `measured.kernels` | Distinct implemented kernel IDs |
| `measured.nonblank_lines` | Lines containing a byte other than ASCII whitespace. CR, LF and CRLF end lines. A final unterminated line counts too. |
| `measured.revisions` | Distinct implemented (kernel ID, version) pairs |
| `measured.source_bytes` | Original UTF-8 source bytes including whitespace and line endings |
