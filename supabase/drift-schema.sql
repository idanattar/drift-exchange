-- DRIFT · memory acquisition · Supabase schema
-- Each visitor session can donate several memories; each donation is one row.

create table if not exists public.drift_donations (
  id          uuid primary key default gen_random_uuid(),
  created_at  timestamptz not null default now(),
  session_id  uuid not null,
  seq         int  not null default 1,                 -- 1st, 2nd, 3rd memory of this visitor
  category    text not null,
  answers     jsonb not null default '[]'::jsonb,      -- [{ "q": "...", "a": "..." }]
  memory      text not null check (char_length(memory) between 1 and 700),
  word_count  int  not null default 0,
  value       int  not null default 0,                 -- the fake market value shown to the visitor
  interest    numeric(3,2),                            -- how interested the machine still was
  flagged     boolean not null default false,
  status      text not null default 'pending' check (status in ('pending','approved','hidden'))
);
create index if not exists drift_donations_created on public.drift_donations (created_at desc);

-- words that hide a memory from the dream board (also filtered in the kiosk before sending)
create table if not exists public.drift_blocklist (word text primary key);
insert into public.drift_blocklist (word) values
  ('fuck'),('shit'),('cunt'),('bitch'),('asshole'),('dick'),('pussy'),('bastard'),('whore'),('slut'),
  ('nigger'),('nigga'),('faggot'),('fag'),('retard'),('kike'),('spic'),('chink'),('tranny'),
  ('rape'),('kill yourself'),('kys'),('nazi'),('heil')
on conflict do nothing;

-- moderation: clean memories go straight to the board, anything matching the blocklist is hidden
create or replace function public.drift_moderate() returns trigger
language plpgsql security definer set search_path = public as $$
begin
  if exists (select 1 from public.drift_blocklist b where new.memory ~* ('\m' || b.word || '\M')) or new.flagged then
    new.flagged := true;  new.status := 'hidden';
  else
    new.status := 'approved';
  end if;
  return new;
end $$;
drop trigger if exists drift_moderate on public.drift_donations;
create trigger drift_moderate before insert on public.drift_donations
  for each row execute function public.drift_moderate();

-- access: the kiosk (anon key) may only add rows; the board (anon key) may only read approved rows
alter table public.drift_donations enable row level security;
alter table public.drift_blocklist enable row level security;
drop policy if exists "kiosk inserts" on public.drift_donations;
create policy "kiosk inserts" on public.drift_donations for insert to anon
  with check (char_length(memory) <= 700);
drop policy if exists "board reads approved" on public.drift_donations;
create policy "board reads approved" on public.drift_donations for select to anon
  using (status = 'approved');
-- no anon policy on drift_blocklist: nobody outside can read or change it
