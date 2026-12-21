import unittest
from taxi import Shift

class DispatchTest(unittest.TestCase):
    def test_ride(self):
        s=Shift()
        self.assertEqual(len(set(s.jobs)),3)
        s.select()
        self.assertEqual(s.index,1)
        fare=s.price
        for phase in (1,2,3,4):
            s.advance()
            self.assertEqual(s.stage,phase)
        self.assertEqual((s.rides,s.total),(1,fare))
        s.advance()
        s.advance()
        s.cancel()
        self.assertEqual((s.stage,s.rides,s.total),(0,1,fare))
