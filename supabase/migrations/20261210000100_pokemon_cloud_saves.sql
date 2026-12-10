-- Partidas de Pokémon en la nube (docs/account-sync/POKEMON_NUBE.md). Incremental y compatible:
-- no borra filas ni objetos; las funciones y columnas de Mario Party 9 y Wii Party siguen igual.
begin;

-- 1. Las revisiones admiten también las partidas de Pokémon: juego 'pokemon', hueco = UUID permanente de la
--    partida y compatibilidad = código de la ROM y su CRC32 (p. ej. IRES:06CE7DD3).
alter table public.account_save_revisions drop constraint account_save_revisions_game_id_check;
alter table public.account_save_revisions add constraint account_save_revisions_game_id_check
    check (game_id in ('mp9', 'wiiparty', 'pokemon'));
alter table public.account_save_revisions drop constraint account_save_revisions_slot_id_check;
alter table public.account_save_revisions add constraint account_save_revisions_slot_id_check check (
    (game_id in ('mp9', 'wiiparty') and slot_id ~ '^[0-9a-f]{8}$')
    or (game_id = 'pokemon' and slot_id ~ '^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$'));
alter table public.account_save_revisions drop constraint account_save_revisions_compatibility_check;
alter table public.account_save_revisions add constraint account_save_revisions_compatibility_check
    check (compatibility ~ '^[A-Z0-9]{4,6}:[A-Za-z0-9._-]{1,80}$');

-- Receta del parche de la Randomlocke (objeto aparte, compartido por todas las revisiones que la usan) y marca
-- de las revisiones antiguas retiradas para ahorrar espacio (la fila se conserva).
alter table public.account_save_revisions
    add column data_sha256 text check (data_sha256 ~ '^[0-9a-f]{64}$'),
    add column pruned_at timestamptz;
create index account_save_revisions_slot_created
    on public.account_save_revisions (user_id, game_id, slot_id, created_at desc);

create table public.account_save_blobs (
    user_id uuid not null references auth.users (id) on delete cascade,
    sha256 text not null check (sha256 ~ '^[0-9a-f]{64}$'),
    byte_size integer not null check (byte_size between 1 and 33554432),
    created_at timestamptz not null default now(),
    primary key (user_id, sha256)
);
alter table public.account_save_blobs enable row level security;
revoke all on public.account_save_blobs from public, anon, authenticated;
grant select on public.account_save_blobs to authenticated;
create policy account_save_own_blobs on public.account_save_blobs
    for select to authenticated using ((select auth.uid()) = user_id);

-- 2. Ficha de cada partida (nombre, edición, modalidad, icono...). La lee el launcher para listar las partidas
--    de la cuenta en un PC nuevo. Solo metadatos del launcher: nunca datos de la ROM.
create table public.account_pokemon_games (
    user_id uuid not null references auth.users (id) on delete cascade,
    game_uuid uuid not null,
    edition text not null check (edition in ('pokemon-black-2', 'pokemon-white-2')),
    metadata jsonb not null check (jsonb_typeof(metadata) = 'object' and octet_length(metadata::text) <= 65536),
    created_at timestamptz not null default now(),
    updated_at timestamptz not null default now(),
    primary key (user_id, game_uuid)
);
alter table public.account_pokemon_games enable row level security;
revoke all on public.account_pokemon_games from public, anon, authenticated;
grant select on public.account_pokemon_games to authenticated;
grant insert (user_id, game_uuid, edition, metadata), update (metadata)
    on public.account_pokemon_games to authenticated;
create function public.account_pokemon_games_touch() returns trigger
language plpgsql set search_path = '' as $$
begin
    new.updated_at := now();
    return new;
end;
$$;
create trigger account_pokemon_games_touch before update on public.account_pokemon_games
    for each row execute function public.account_pokemon_games_touch();
create policy account_pokemon_games_select_own on public.account_pokemon_games
    for select to authenticated using ((select auth.uid()) = user_id);
create policy account_pokemon_games_insert_own on public.account_pokemon_games
    for insert to authenticated with check ((select auth.uid()) = user_id);
-- Límite de 200 partidas por cuenta. Va en un disparador: una subconsulta a la propia tabla dentro de la política
-- provoca recursión infinita de RLS (42P17).
create function public.account_pokemon_games_limit() returns trigger
language plpgsql set search_path = '' as $$
begin
    if (select count(*) from public.account_pokemon_games as g where g.user_id = new.user_id) >= 200 then
        raise exception 'account_pokemon_games: límite de partidas alcanzado' using errcode = 'check_violation';
    end if;
    return new;
end;
$$;
create trigger account_pokemon_games_limit before insert on public.account_pokemon_games
    for each row execute function public.account_pokemon_games_limit();
create policy account_pokemon_games_update_own on public.account_pokemon_games
    for update to authenticated using ((select auth.uid()) = user_id) with check ((select auth.uid()) = user_id);

-- 3. Storage: mismo bucket privado. Rutas nuevas: <uid>/pokemon/<partida>/<revisión> y <uid>/blobs/<sha256>.
drop policy wiiports_saves_insert_own on storage.objects;
create policy wiiports_saves_insert_own on storage.objects for insert to authenticated
    with check (
        bucket_id = 'wiiports-saves'
        and (storage.foldername(name))[1] = (select auth.uid())::text
        and (
            name ~ '^[0-9a-f-]{36}/(mp9|wiiparty)/[0-9a-f]{8}/[0-9a-f-]{36}$'
            or name ~ '^[0-9a-f-]{36}/pokemon/[0-9a-f-]{36}/[0-9a-f-]{36}$'
            or name ~ '^[0-9a-f-]{36}/blobs/[0-9a-f]{64}$'
        )
    );
-- Borrado: solo objetos propios de revisiones ya retiradas (account_prune_saves).
create policy wiiports_saves_delete_pruned on storage.objects for delete to authenticated
    using (
        bucket_id = 'wiiports-saves'
        and (storage.foldername(name))[1] = (select auth.uid())::text
        and exists (select 1 from public.account_save_revisions as r
                    where r.user_id = (select auth.uid()) and r.storage_key = name and r.pruned_at is not null)
    );

-- 4. Funciones.
create function public.account_save_usage(uid uuid) returns bigint
language sql stable security definer set search_path = '' as $$
    select coalesce((select sum(r.byte_size) from public.account_save_revisions as r
                     where r.user_id = uid and r.pruned_at is null), 0)
         + coalesce((select sum(b.byte_size) from public.account_save_blobs as b where b.user_id = uid), 0);
$$;
revoke all on function public.account_save_usage(uuid) from public, anon, authenticated;

create function public.account_register_blob(content_hash text, content_size integer) returns jsonb
language plpgsql security definer set search_path = '' as $$
declare
    uid uuid := auth.uid();
    key text;
begin
    if uid is null then
        raise exception 'authentication required' using errcode = '42501';
    end if;
    if content_hash is null or content_hash !~ '^[0-9a-f]{64}$' or content_size is null
       or content_size not between 1 and 33554432 then
        raise exception 'invalid blob metadata' using errcode = '22023';
    end if;
    perform pg_catalog.pg_advisory_xact_lock(pg_catalog.hashtextextended(uid::text, 827156));
    perform 1 from public.account_save_blobs as b where b.user_id = uid and b.sha256 = content_hash;
    if found then
        return jsonb_build_object('status', 'registered');
    end if;
    if public.account_save_usage(uid) + content_size > 268435456 then
        raise exception 'account save quota exceeded' using errcode = '54000';
    end if;
    key := uid::text || '/blobs/' || content_hash;
    perform 1 from storage.objects as o where o.bucket_id = 'wiiports-saves' and o.name = key
        and o.metadata->>'size' = content_size::text;
    if not found then
        raise exception 'blob object missing or wrong size' using errcode = '22023';
    end if;
    insert into public.account_save_blobs (user_id, sha256, byte_size) values (uid, content_hash, content_size);
    return jsonb_build_object('status', 'registered');
end;
$$;
revoke all on function public.account_register_blob(text, integer) from public, anon, authenticated;
grant execute on function public.account_register_blob(text, integer) to authenticated;

-- Igual que account_commit_save, con Pokémon y la receta opcional. Nunca sobrescribe: si el head no es el
-- esperado, la revisión queda registrada como rama aparte y se devuelve 'conflict'.
create function public.account_commit_save_v2(
    expected_head uuid,
    new_revision uuid,
    save_game text,
    save_slot text,
    content_hash text,
    content_size integer,
    port_compatibility text,
    source_device uuid,
    data_blob text
) returns jsonb
language plpgsql
security definer
set search_path = ''
as $$
declare
    uid uuid := auth.uid();
    head uuid;
    current_version bigint;
    candidate public.account_save_revisions%rowtype;
    key text;
begin
    if uid is null then
        raise exception 'authentication required' using errcode = '42501';
    end if;
    if new_revision is null or source_device is null or save_game is null
       or save_game not in ('mp9', 'wiiparty', 'pokemon') or save_slot is null
       or not ((save_game in ('mp9', 'wiiparty') and save_slot ~ '^[0-9a-f]{8}$')
               or (save_game = 'pokemon' and save_slot ~ '^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$'))
       or content_hash is null or content_hash !~ '^[0-9a-f]{64}$'
       or content_size is null or content_size not between 1 and 33554432
       or port_compatibility is null or port_compatibility !~ '^[A-Z0-9]{4,6}:[A-Za-z0-9._-]{1,80}$'
       or (data_blob is not null and data_blob !~ '^[0-9a-f]{64}$')
       or new_revision is not distinct from expected_head then
        raise exception 'invalid revision metadata' using errcode = '22023';
    end if;

    perform pg_catalog.pg_advisory_xact_lock(pg_catalog.hashtextextended(uid::text, 827156));
    select h.revision_id, h.version into head, current_version
        from public.account_save_heads as h
        where h.user_id = uid and h.game_id = save_game and h.slot_id = save_slot;
    select * into candidate from public.account_save_revisions as r
        where r.revision_id = new_revision and r.user_id = uid;
    if found then
        if candidate.game_id <> save_game or candidate.slot_id <> save_slot
           or candidate.parent_revision_id is distinct from expected_head or candidate.sha256 <> content_hash
           or candidate.byte_size <> content_size or candidate.compatibility <> port_compatibility
           or candidate.device_id <> source_device or candidate.data_sha256 is distinct from data_blob then
            raise exception 'revision already exists with different metadata' using errcode = '22023';
        end if;
        return jsonb_build_object('status', case when head = new_revision then 'committed' else 'conflict' end,
                                  'head', head, 'version', coalesce(current_version, 0));
    end if;
    if data_blob is not null then
        perform 1 from public.account_save_blobs as b where b.user_id = uid and b.sha256 = data_blob;
        if not found then
            raise exception 'data blob not registered' using errcode = '22023';
        end if;
    end if;
    if public.account_save_usage(uid) + content_size > 268435456 then
        raise exception 'account save quota exceeded' using errcode = '54000';
    end if;
    key := uid::text || '/' || save_game || '/' || save_slot || '/' || new_revision::text;
    perform 1 from storage.objects as o where o.bucket_id = 'wiiports-saves' and o.name = key
        and o.metadata->>'size' = content_size::text;
    if not found then
        raise exception 'save object missing or wrong size' using errcode = '22023';
    end if;

    insert into public.account_save_revisions
        (revision_id, user_id, game_id, slot_id, parent_revision_id, sha256, byte_size, compatibility, device_id, data_sha256)
        values (new_revision, uid, save_game, save_slot, expected_head, content_hash, content_size, port_compatibility,
                source_device, data_blob);
    if head is distinct from expected_head then
        return jsonb_build_object('status', 'conflict', 'head', head, 'version', coalesce(current_version, 0));
    end if;
    insert into public.account_save_heads (user_id, game_id, slot_id, revision_id, version)
    values (uid, save_game, save_slot, new_revision, 1)
    on conflict (user_id, game_id, slot_id) do update
        set revision_id = excluded.revision_id, version = public.account_save_heads.version + 1
    returning version into current_version;
    return jsonb_build_object('status', 'committed', 'head', new_revision, 'version', current_version);
end;
$$;
revoke all on function public.account_commit_save_v2(uuid, uuid, text, text, text, integer, text, uuid, text)
    from public, anon, authenticated;
grant execute on function public.account_commit_save_v2(uuid, uuid, text, text, text, integer, text, uuid, text)
    to authenticated;

-- Retira revisiones antiguas de una partida y devuelve sus objetos para que el cliente los borre. Conserva
-- siempre el head, las `keep` más recientes y la punta de cada rama (copias de un conflicto).
create function public.account_prune_saves(save_game text, save_slot text, keep integer) returns jsonb
language plpgsql security definer set search_path = '' as $$
declare
    uid uuid := auth.uid();
    keys jsonb;
begin
    if uid is null then
        raise exception 'authentication required' using errcode = '42501';
    end if;
    if keep is null or keep < 10 or keep > 1000 then
        raise exception 'invalid keep' using errcode = '22023';
    end if;
    perform pg_catalog.pg_advisory_xact_lock(pg_catalog.hashtextextended(uid::text, 827156));
    with ranked as (
        select r.revision_id, row_number() over (order by r.created_at desc) as n
        from public.account_save_revisions as r
        where r.user_id = uid and r.game_id = save_game and r.slot_id = save_slot and r.pruned_at is null
    ), doomed as (
        update public.account_save_revisions as r set pruned_at = now()
        from ranked
        where r.revision_id = ranked.revision_id and r.user_id = uid and ranked.n > keep
          and not exists (select 1 from public.account_save_heads as h
                          where h.user_id = uid and h.revision_id = r.revision_id)
          and exists (select 1 from public.account_save_revisions as c
                      where c.user_id = uid and c.parent_revision_id = r.revision_id)
        returning r.storage_key
    )
    select coalesce(jsonb_agg(storage_key), '[]'::jsonb) into keys from doomed;
    -- Objetos de revisiones retiradas antes cuyo borrado no llegó a confirmarse.
    select coalesce(jsonb_agg(o.name), '[]'::jsonb) || keys into keys
        from storage.objects as o
        join public.account_save_revisions as r on r.storage_key = o.name
        where o.bucket_id = 'wiiports-saves' and r.user_id = uid and r.game_id = save_game
          and r.slot_id = save_slot and r.pruned_at is not null and r.pruned_at < now();
    return jsonb_build_object('status', 'ok', 'objects', keys);
end;
$$;
revoke all on function public.account_prune_saves(text, text, integer) from public, anon, authenticated;
grant execute on function public.account_prune_saves(text, text, integer) to authenticated;

commit;
