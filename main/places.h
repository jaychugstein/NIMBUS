// NIMBUS: the places you can pick from a list. Type a town to find anywhere else.
#pragma once
typedef struct { const char *name, *region, *cc; float lat, lon; } spot_t;
typedef struct { const char *group; const spot_t *s; int n; } group_t;

static const spot_t SP_CA[] = {
 {"St. John's","Newfoundland","CA",47.56f,-52.71f},{"Halifax","Nova Scotia","CA",44.65f,-63.58f},{"Charlottetown","PEI","CA",46.24f,-63.13f},
 {"Moncton","New Brunswick","CA",46.09f,-64.78f},{"Fredericton","New Brunswick","CA",45.96f,-66.64f},{"Quebec City","Quebec","CA",46.81f,-71.21f},
 {"Montreal","Quebec","CA",45.50f,-73.57f},{"Ottawa","Ontario","CA",45.42f,-75.70f},{"Kingston","Ontario","CA",44.23f,-76.49f},
 {"Toronto","Ontario","CA",43.65f,-79.38f},{"Hamilton","Ontario","CA",43.26f,-79.87f},{"Niagara Falls","Ontario","CA",43.09f,-79.08f},
 {"Kitchener","Ontario","CA",43.45f,-80.49f},{"London","Ontario","CA",42.98f,-81.25f},{"Windsor","Ontario","CA",42.31f,-83.04f},
 {"Sudbury","Ontario","CA",46.49f,-80.99f},{"Thunder Bay","Ontario","CA",48.38f,-89.25f},{"Winnipeg","Manitoba","CA",49.90f,-97.14f},
 {"Regina","Saskatchewan","CA",50.45f,-104.61f},{"Saskatoon","Saskatchewan","CA",52.13f,-106.67f},{"Calgary","Alberta","CA",51.05f,-114.07f},
 {"Banff","Alberta","CA",51.18f,-115.57f},{"Edmonton","Alberta","CA",53.55f,-113.49f},{"Kelowna","British Columbia","CA",49.89f,-119.50f},
 {"Vancouver","British Columbia","CA",49.28f,-123.12f},{"Victoria","British Columbia","CA",48.43f,-123.37f},{"Whitehorse","Yukon","CA",60.72f,-135.06f},
 {"Yellowknife","Northwest Terr.","CA",62.45f,-114.37f},{"Iqaluit","Nunavut","CA",63.75f,-68.52f},
};
static const spot_t SP_US[] = {
 {"New York","New York","US",40.71f,-74.01f},{"Boston","Massachusetts","US",42.36f,-71.06f},{"Philadelphia","Pennsylvania","US",39.95f,-75.17f},
 {"Washington","D.C.","US",38.91f,-77.04f},{"Buffalo","New York","US",42.89f,-78.88f},{"Detroit","Michigan","US",42.33f,-83.05f},
 {"Chicago","Illinois","US",41.88f,-87.63f},{"Minneapolis","Minnesota","US",44.98f,-93.27f},{"Atlanta","Georgia","US",33.75f,-84.39f},
 {"Nashville","Tennessee","US",36.16f,-86.78f},{"Miami","Florida","US",25.76f,-80.19f},{"Orlando","Florida","US",28.54f,-81.38f},
 {"New Orleans","Louisiana","US",29.95f,-90.07f},{"Houston","Texas","US",29.76f,-95.37f},{"Dallas","Texas","US",32.78f,-96.80f},
 {"Austin","Texas","US",30.27f,-97.74f},{"Denver","Colorado","US",39.74f,-104.99f},{"Phoenix","Arizona","US",33.45f,-112.07f},
 {"Las Vegas","Nevada","US",36.17f,-115.14f},{"Salt Lake City","Utah","US",40.76f,-111.89f},{"Los Angeles","California","US",34.05f,-118.24f},
 {"San Diego","California","US",32.72f,-117.16f},{"San Francisco","California","US",37.77f,-122.42f},{"Portland","Oregon","US",45.52f,-122.68f},
 {"Seattle","Washington","US",47.61f,-122.33f},{"Anchorage","Alaska","US",61.22f,-149.90f},{"Honolulu","Hawaii","US",21.31f,-157.86f},
};
static const spot_t SP_UK[] = {
 {"London","England","GB",51.51f,-0.13f},{"Bristol","England","GB",51.45f,-2.59f},{"Birmingham","England","GB",52.49f,-1.89f},
 {"Manchester","England","GB",53.48f,-2.24f},{"Liverpool","England","GB",53.41f,-2.98f},{"Leeds","England","GB",53.80f,-1.55f},
 {"Newcastle","England","GB",54.98f,-1.61f},{"Cardiff","Wales","GB",51.48f,-3.18f},{"Edinburgh","Scotland","GB",55.95f,-3.19f},
 {"Glasgow","Scotland","GB",55.86f,-4.25f},{"Aberdeen","Scotland","GB",57.15f,-2.09f},{"Belfast","Northern Ireland","GB",54.60f,-5.93f},
 {"Dublin","Ireland","IE",53.35f,-6.26f},{"Cork","Ireland","IE",51.90f,-8.47f},{"Galway","Ireland","IE",53.27f,-9.05f},
};
static const spot_t SP_AU[] = {
 {"Sydney","New South Wales","AU",-33.87f,151.21f},{"Canberra","ACT","AU",-35.28f,149.13f},{"Melbourne","Victoria","AU",-37.81f,144.96f},
 {"Hobart","Tasmania","AU",-42.88f,147.33f},{"Adelaide","South Australia","AU",-34.93f,138.60f},{"Perth","Western Australia","AU",-31.95f,115.86f},
 {"Darwin","Northern Territory","AU",-12.46f,130.84f},{"Brisbane","Queensland","AU",-27.47f,153.03f},{"Cairns","Queensland","AU",-16.92f,145.77f},
 {"Auckland","New Zealand","NZ",-36.85f,174.76f},{"Wellington","New Zealand","NZ",-41.29f,174.78f},{"Christchurch","New Zealand","NZ",-43.53f,172.64f},
 {"Queenstown","New Zealand","NZ",-45.03f,168.66f},
};
static const spot_t SP_WORLD[] = {
 {"Reykjavik","Iceland","IS",64.15f,-21.94f},{"Paris","France","FR",48.86f,2.35f},{"Amsterdam","Netherlands","NL",52.37f,4.90f},
 {"Berlin","Germany","DE",52.52f,13.40f},{"Rome","Italy","IT",41.90f,12.50f},{"Madrid","Spain","ES",40.42f,-3.70f},
 {"Lisbon","Portugal","PT",38.72f,-9.14f},{"Athens","Greece","GR",37.98f,23.73f},{"Stockholm","Sweden","SE",59.33f,18.07f},
 {"Oslo","Norway","NO",59.91f,10.75f},{"Cairo","Egypt","EG",30.04f,31.24f},{"Nairobi","Kenya","KE",-1.29f,36.82f},
 {"Johannesburg","South Africa","ZA",-26.20f,28.05f},{"Cape Town","South Africa","ZA",-33.92f,18.42f},{"Dubai","UAE","AE",25.20f,55.27f},
 {"Mumbai","India","IN",19.08f,72.88f},{"Delhi","India","IN",28.61f,77.21f},{"Bangkok","Thailand","TH",13.76f,100.50f},
 {"Singapore","Singapore","SG",1.35f,103.82f},{"Manila","Philippines","PH",14.60f,120.98f},{"Hong Kong","China","HK",22.32f,114.17f},
 {"Tokyo","Japan","JP",35.68f,139.69f},{"Seoul","South Korea","KR",37.57f,126.98f},{"Mexico City","Mexico","MX",19.43f,-99.13f},
 {"Cancun","Mexico","MX",21.16f,-86.85f},{"Kingston","Jamaica","JM",18.02f,-76.80f},{"Nassau","Bahamas","BS",25.05f,-77.35f},
 {"Rio de Janeiro","Brazil","BR",-22.91f,-43.17f},{"Buenos Aires","Argentina","AR",-34.60f,-58.38f},{"Lima","Peru","PE",-12.05f,-77.04f},
 {"North Pole","The Arctic","",89.90f,0.0f},{"McMurdo Station","Antarctica","AQ",-77.85f,166.67f},
};
#define NS(a) (int)(sizeof a/sizeof *a)
static const group_t GROUPS[] = {
 {"Canada",SP_CA,NS(SP_CA)},{"United States",SP_US,NS(SP_US)},{"UK and Ireland",SP_UK,NS(SP_UK)},
 {"Australia and NZ",SP_AU,NS(SP_AU)},{"World cities",SP_WORLD,NS(SP_WORLD)},
};
#define NGROUPS NS(GROUPS)
