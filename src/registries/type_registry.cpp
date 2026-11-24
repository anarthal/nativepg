//
// Copyright (c) 2025 Ruben Perez Hidalgo (rubenperez038 at gmail dot com)
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#include "nativepg/registries/types_registry.hpp"

namespace nativepg::registries {

const std::string_view types_registry::main_sql = R"sql(
WITH path_order AS (
    -- Unnest the search path and assign sequence numbers
    SELECT
        schema_name,
        ordinality::int2 AS seqno
    FROM unnest(current_schemas(false)) WITH ORDINALITY AS t(schema_name, ordinality)
)
SELECT
    -- oid is unique in database
    t.oid AS type_oid,
    -- type name is unique in schema
    n.nspname AS schema_name,
    t.typname AS type_name,
    t.typdelim AS type_delimeter,
    -- Only return the search_path sequence number if the type is explicitly visible in the search_path
    p.seqno as schema_path_seqno,
    -- Is it an array? True if the type has an element type and typlen is variable (-1)
    CASE
        WHEN t.typlen = -1 and t.typelem !=0 THEN t.typelem
        ELSE NULL
    END AS array_element_oid,
    -- Is it an Enum type? ('e' stands for enum in typtype)
    -- Is it a Domain type? ('d' stands for domain in typtype)
    -- Is it a Composite type? ('c' stands for composite in typtype)
    -- Is it a Pseudo-type? ('p' stands for pseudo-type in typtype, like record, void)
    t.typtype as type
FROM pg_catalog.pg_type t
JOIN pg_catalog.pg_namespace n ON n.oid = t.typnamespace
-- Left join ensures we see ALL types, even if they aren't in the active search_path
LEFT JOIN path_order p ON p.schema_name = n.nspname
WHERE
    -- 0. We don't want the static oids
    t.oid >= 16400
AND
    pg_catalog.pg_type_is_visible(t.oid)
AND
    -- 1. Exclude composite types directly tied to real tables, views, or foreign tables
    (t.typrelid = 0 OR EXISTS (
        SELECT 1
        FROM pg_catalog.pg_class c
        WHERE c.oid = t.typrelid AND c.relkind = 'c' -- Keep only standalone composite types
    ))
    -- 2. Exclude the automatic array types generated for those table composite types
    AND NOT EXISTS (
        SELECT 1
        FROM pg_catalog.pg_type base
        JOIN pg_catalog.pg_class c ON c.oid = base.typrelid
        WHERE base.oid = t.typelem
          AND c.relkind != 'c'
    )
ORDER BY
    type_name,
    schema_path_seqno nulls last -- < Get first type in schema_path
;
    )sql";
} // namespace nativepg::registries
