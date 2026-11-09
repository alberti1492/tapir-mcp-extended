import copy
import unittest
from tapir_archicad_mcp.extensions.zone_verification import verify_zone_quantities


class ZoneVerificationTests(unittest.TestCase):
    def setUp(self):
        self.parameters = {'zonesWithSettings':[{'elementId':{'guid':'zone'},'settings':{'parameters':{'reducePercent':10},'polygon':{'coordinates':[{'x':40,'y':6},{'x':45,'y':6}]}}}]}
        self.response = {'results':[{'success':False,'verified':False,'quantitiesVerified':False,'error':{'code':-2130313215},'actualSettings':copy.deepcopy(self.parameters['zonesWithSettings'][0]['settings']),'footprint':{'area':14,'perimeter':20},'manual':True}]}
        self.calls = []
        self.reads = 0

    def read(self, name, parameters):
        self.calls.append(name)
        self.assertIn(name, ['GetQuantitiesOfElements','GetZoneSettings'])
        if name == 'GetZoneSettings':return {'results':[{'success':True,'settings':self.parameters['zonesWithSettings'][0]['settings']}]}
        self.reads += 1
        return {'quantitiesOfElements':[{'quantities':{'area':14 if self.reads > 1 else 11,'perimeter':20 if self.reads > 1 else 18,'calculatedArea':12.6,'volume':39.2}}]}

    def test_waits_for_native_values_without_repeating_write(self):
        r=verify_zone_quantities(self.parameters,self.response,self.read,sleep=lambda _:None)
        self.assertTrue(r['results'][0]['success']);self.assertTrue(r['results'][0]['quantitiesVerified'])
        self.assertEqual(r['results'][0]['quantities']['area'],14)
        self.assertEqual(r['results'][0]['quantityVerificationAttempts'],2)
        self.assertFalse(self.response['results'][0]['success'])

    def test_parameter_mismatch_never_certified(self):
        self.response['results'][0]['actualSettings']['parameters']['reducePercent']=20
        r=verify_zone_quantities(self.parameters,self.response,self.read,sleep=lambda _:None)
        self.assertFalse(r['results'][0]['success']);self.assertEqual(self.calls,[])

    def test_unrelated_error_never_retried(self):
        self.response['results'][0]['error']['code']=-1
        verify_zone_quantities(self.parameters,self.response,self.read,sleep=lambda _:None)
        self.assertEqual(self.calls,[])

    def test_deadline_keeps_failure_and_pending_state(self):
        def stale(name,p):return {'quantitiesOfElements':[{'quantities':{'area':11,'perimeter':18,'calculatedArea':11,'volume':39.2}}]}
        r=verify_zone_quantities(self.parameters,self.response,stale,sleep=lambda _:None,attempts=2)
        self.assertFalse(r['results'][0]['success']);self.assertTrue(r['results'][0]['quantityReadBackPending'])

    def test_read_failure_retains_applied_state(self):
        def failure(name,p):raise TimeoutError('native read timed out')
        r=verify_zone_quantities(self.parameters,self.response,failure,sleep=lambda _:None)
        self.assertIn('timed out',r['results'][0]['quantityReadBackError']);self.assertIn('actualSettings',r['results'][0])

    def test_successful_write_no_extra_reads(self):
        self.response['results'][0]['success']=True
        verify_zone_quantities(self.parameters,self.response,self.read,sleep=lambda _:None)
        self.assertEqual(self.calls,[])

    def test_concurrent_change_is_not_hidden(self):
        def read(name,p):
            if name=='GetZoneSettings':return {'results':[{'success':True,'settings':{'name':'different'}}]}
            return {'quantitiesOfElements':[{'quantities':{'area':14,'perimeter':20,'calculatedArea':12.6,'volume':39.2}}]}
        r=verify_zone_quantities(self.parameters,self.response,read,sleep=lambda _:None,attempts=2)
        self.assertFalse(r['results'][0]['success'])

    def test_automatic_native_readback(self):
        self.response['results'][0].pop('footprint');self.response['results'][0]['manual']=False
        r=verify_zone_quantities(self.parameters,self.response,self.read,sleep=lambda _:None)
        self.assertTrue(r['results'][0]['success'])

    def test_automatic_error_and_parameter_mismatch_not_certified(self):
        self.response['results'][0]['manual']=False
        self.response['results'][0]['actualSettings']['parameters']['reducePercent']=20
        r=verify_zone_quantities(self.parameters,self.response,self.read,sleep=lambda _:None)
        self.assertFalse(r['results'][0]['success']);self.assertEqual(self.calls,[])


if __name__=='__main__':unittest.main()
