"""Small deterministic search; no vectors, network calls or model dependency."""
import re


def words(text):
    split = re.sub(r'([a-z0-9])([A-Z])', r'\1 \2', text)
    return {word[:-1] if len(word) > 3 and word.endswith('s') else word for word in re.findall(r'[a-z0-9]+', split.lower())}


def select_commands(catalog, query=None, limit=None):
    entries = list(catalog.values())
    if query and query.strip():
        wanted = words(query)
        scored = []
        for item in entries:
            label = item['name'] + ' ' + item.get('title', '')
            name_words = words(label)
            all_words = name_words | words(item['description'])
            exact = query.casefold() in {item['name'].casefold(), item.get('title', '').casefold()}
            matches = wanted & all_words
            if not matches and not exact:
                continue
            score = 1000 * exact + 20 * len(wanted & name_words) + 3 * len(matches) + 10 * (wanted <= all_words)
            scored.append((score, item))
        entries = [item for _, item in sorted(scored, key=lambda pair: (-pair[0], pair[1]['name']))]
        limit = limit or 20
    return entries if limit is None else entries[:limit]
