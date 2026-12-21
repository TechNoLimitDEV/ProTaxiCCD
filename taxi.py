"""Local dispatch. No network, game memory or simulated passenger APIs."""
from itertools import permutations
from random import sample
import time

STOPS=['Старый район','Современный район','Южный район','Деловой район','Загородное шоссе']
POINTS=[(42,64),(135,30),(177,103),(242,48),(301,95)]


class Shift:
    def __init__(self):
        self.total=self.rides=self.stage=self.index=0
        self.refresh()

    def refresh(self):
        if self.stage:
            return
        self.jobs=sample(list(permutations(range(len(STOPS)),2)),3)
        self.index=0

    def select(self):
        if not self.stage:
            self.index=(self.index+1)%3

    @property
    def price(self):
        a,b=self.jobs[self.index]
        return 170+55*abs(a-b)+20*b

    def advance(self):
        if self.stage==0:
            self.started=time.monotonic()
        if self.stage==3:
            self.total+=self.price
            self.rides+=1
        self.stage=(self.stage+1)%5
        if not self.stage:
            self.refresh()

    def cancel(self):
        if self.stage in (1,2,3):
            self.stage=0
            self.refresh()
