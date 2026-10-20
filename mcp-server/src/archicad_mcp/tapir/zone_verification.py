"""Read back delayed native Zone quantities without ever repeating a write."""
import copy
import math
import time


def _matches(actual, expected):
    if isinstance(expected, dict):
        return isinstance(actual, dict) and all(k in actual and _matches(actual[k], v) for k, v in expected.items())
    if isinstance(expected, list):
        return isinstance(actual, list) and len(actual) == len(expected) and all(_matches(a, b) for a, b in zip(actual, expected))
    if isinstance(expected, bool):
        return isinstance(actual, bool) and actual == expected
    if isinstance(expected, (int, float)):
        return isinstance(actual, (int, float)) and not isinstance(actual, bool) and math.isfinite(actual) and math.isfinite(expected) and abs(actual - expected) <= 1e-8
    return type(actual) is type(expected) and actual == expected


def verify_zone_quantities(parameters, response, read, sleep=time.sleep, attempts=12, interval=.25):
    items = parameters.get('zonesWithSettings', [])
    results = response.get('results') if isinstance(response, dict) else None
    if not isinstance(results, list) or len(results) != len(items):
        return response
    pending = []
    for index, (requested, result) in enumerate(zip(items, results)):
        footprint = result.get('footprint', {})
        has_footprint = (isinstance(footprint.get('area'), (int, float)) and footprint['area'] > 0
                         and isinstance(footprint.get('perimeter'), (int, float)))
        if (result.get('success') is False and result.get('quantitiesVerified') is False
                and result.get('error', {}).get('code') == -2130313215
                and _matches(result.get('actualSettings'), requested.get('settings', {}))
                and (has_footprint or result.get('manual') is False)):
            pending.append(index)
    if not pending:
        return response
    observed_response = copy.deepcopy(response)
    sleep(.75)
    for attempt in range(1, attempts + 1):
        # Waiting is outside Archicad, so its idle/update work can run.
        sleep(interval)
        elements = [{'elementId': items[i]['elementId']} for i in pending]
        try:
            quantities = read('GetQuantitiesOfElements', {'elements': elements})['quantitiesOfElements']
            if len(quantities) != len(pending):
                raise ValueError('Quantity response length differs.')
            matching = []
            for index, quantity in zip(pending, quantities):
                q = quantity.get('quantities', {})
                f = results[index].get('footprint')
                finite = all(isinstance(q.get(k), (int, float)) and not isinstance(q[k], bool) and math.isfinite(q[k]) for k in ('area', 'calculatedArea', 'perimeter', 'volume'))
                if (finite and q['area'] >= 0 and q['perimeter'] >= 0
                        and (results[index].get('manual') is False or
                             (abs(q['area'] - f['area']) <= 1e-6 and abs(q['perimeter'] - f['perimeter']) <= 1e-6))):
                    matching.append((index, q))
            if not matching:
                continue
            fresh = read('GetZoneSettings', {'elements': [{'elementId': items[i]['elementId']} for i, _ in matching]})['results']
            if len(fresh) != len(matching):
                raise ValueError('Zone response length differs.')
            for (index, q), actual in zip(matching, fresh):
                if not actual.get('success') or not _matches(actual.get('settings'), items[index]['settings']):
                    continue
                result = observed_response['results'][index]
                result.pop('error', None)
                result.pop('actualSettings', None)
                result.update(success=True, verified=True, settingsVerified=True, quantitiesVerified=True,
                              settings=actual['settings'], quantities=q,
                              deferredQuantityVerificationRequired=False,
                              quantityVerificationAttempts=attempt, quantityVerificationMethod='native read-back after idle')
                pending.remove(index)
        except Exception as error:
            for index in pending:
                observed_response['results'][index]['quantityReadBackError'] = str(error)
            break
        if not pending:
            break
    for index in pending:
        observed_response['results'][index]['quantityReadBackPending'] = True
    return observed_response
