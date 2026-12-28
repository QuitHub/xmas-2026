# Clearance model of the early paper layout, not measurements of either finished case.
from math import *
# y is distance towards player in plan, z is vertical down from hinge.
# Actual section in plan with the lid's front rim against hinge when closed.
# Servo plinth and cover section with a flat face guard and a free 12.5 mm rim.
# Check every angle, including all intersections of a cover edge with the deck plane.
def sweep(ang,coverDepth=28.5):
 a = radians(ang)
 ca,sa=cos(a),sin(a)
 def loc(y,h):return y*ca+h*sa, h*ca-y*sa
 def limits(poly):
  points=[(y,h) for y,h in poly if h>=12.5-1e-8]
  for (x1,y1),(x2,y2) in zip(poly,poly[1:]+poly[:1]):
   if (y1-12.5)*(y2-12.5)<0:
    points.append((x1+(x2-x1)*(12.5-y1)/(y2-y1),12.5))
  return points
 cover=[loc(y,h) for y,h in ((35,7),(71,7),(71,coverDepth),(35,coverDepth))]
 plinth=[loc(y,h) for y,h in ((33,0),(73,0),(73,7),(33,7))]
 assert not limits(plinth)
 assert all(y>15 for y,z in cover if z>0)
 return limits(cover)
points=[]
for k in range(10501):
 p=sweep(k*.01)
 if p: points+=p
near=min(x for x,y in points)
far=max(x for x,y in points)
depth=max(y for x,y in points)
print('Nominal margins at near wall, far wall and floor (mm)', near-26, 80-far, 33-depth)
assert near-26>=3 and 80-far>=3 and 33-depth>=3
assert 5+15+2.5+1+12.5+2.5+35+5==78.5
