import math,unittest
from tools.world_builder import xy,ORIGIN,rings,inside,num
class MetricTest(unittest.TestCase):
    def test_scale(self):
        n,e=ORIGIN
        self.assertEqual(xy(dict(lat=n,lon=e)),[0,0])
        self.assertAlmostEqual(xy(dict(lat=n+.001,lon=e))[0],111.33,delta=.03)
        self.assertAlmostEqual(xy(dict(lat=n,lon=e+.001))[1],62.78,delta=.03)
    def test_rings(self):
        ring=rings([[(0,0),(0,1)],[(1,1),(0,1)],[(1,1),(1,0),(0,0)]])[0]
        self.assertTrue(inside((.5,.5),ring))
        self.assertFalse(inside((2,0),ring))
        with self.assertRaises(ValueError): rings([[(0,1),(1,2)]])
    def test_height(self):
        self.assertEqual(num('15,5 m'),15.5)
        self.assertIsNone(num('50 ft'))
        self.assertIsNone(num('3;5'))
