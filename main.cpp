#include <chrono>
#include <iostream>
#include <map>
#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>

//Google Gemini solution
glm::dvec3 getSunDirectionGemini(std::chrono::sys_time<std::chrono::milliseconds> time) {
    using namespace std::chrono;

    // 1. Days since J2000.0 (January 1, 2000, 12:00:00 UTC)
    // J2000 is 946728000 seconds after the Unix Epoch
    auto j2000 = sys_days{2000y/January/1} + 12h;
    double days_since_j2000 = duration_cast<duration<double, std::ratio<86400>>>(time - j2000).count();

    // 2. Calculate Mean Longitude of the Sun (Simplified)
    // The Sun moves ~0.9856 degrees per day.
    // At J2000, the Mean Longitude was ~280.46 degrees.
    double L = 280.46 + 0.9856474 * days_since_j2000;

    // 3. Convert to Radians and normalize
    double lambda = L * (std::numbers::pi / 180.0);

    // 4. Axial Tilt (Obliquity)
    double epsilon = 23.439 * (std::numbers::pi / 180.0);

    // 5. Sun position in Ecliptic coordinates (assuming circular orbit)
    // On the Equinox (lambda = 0), this yields {1, 0, 0}
    glm::dvec3 sun_ecliptic = {
        std::cos(lambda),
        std::sin(lambda) * std::cos(epsilon),
        std::sin(lambda) * std::sin(epsilon)
    };

    // 6. Earth's Rotation (Greenwich Sidereal Time)
    // We need to know which way the Prime Meridian is facing.
    // At 12:00 UTC, the Sun is roughly at Longitude 0.
    // A simple approximation:
    auto day_fraction = (time.time_since_epoch() % 24h).count() / (double)duration_cast<milliseconds>(24h).count();

    // This angle aligns the Earth's rotation so that at noon UTC,
    // the +X axis (Long 0) faces the general direction of the sun.
    double rotation_angle = 2.0 * std::numbers::pi * (day_fraction - 0.72);

    // Rotate Sun vector around Z-axis (Earth's rotation)
    double cosR = std::cos(-rotation_angle);
    double sinR = std::sin(-rotation_angle);

    return {
        sun_ecliptic.x * cosR - sun_ecliptic.y * sinR,
        sun_ecliptic.x * sinR + sun_ecliptic.y * cosR,
        sun_ecliptic.z
    };
}

// Astronomical constants (simplified)
constexpr double J2000 = 2451545.0; // Julian date for Jan 1, 2000 12:00 UTC
constexpr double DAYS_PER_YEAR = 365.2422;
constexpr double OBLIQUITY = 23.439281 * M_PI / 180.0; // Earth's axial tilt

// Convert UTC time to Julian Date (simplified)
double toJulianDateDeepSeek(const std::chrono::sys_time<std::chrono::milliseconds>& utc) {
    auto days = std::chrono::floor<std::chrono::days>(utc);
    auto time_of_day = utc - days;

    std::chrono::year_month_day ymd{days};
    int year = int(ymd.year());
    unsigned month = unsigned(ymd.month());
    unsigned day = unsigned(ymd.day());

    auto hours = std::chrono::duration_cast<std::chrono::hours>(time_of_day);
    auto minutes = std::chrono::duration_cast<std::chrono::minutes>(time_of_day - hours);
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(time_of_day - hours - minutes);

    double hour_fraction = hours.count() + minutes.count()/60.0 + seconds.count()/3600.0;

    // Simplified Julian Date calculation
    if (month <= 2) {
        year--;
        month += 12;
    }

    double A = int(year/100);
    double B = 2 - A + int(A/4);

    return int(365.25*(year+4716)) + int(30.6001*(month+1)) + day + B - 1524.5 + hour_fraction/24.0;
}


// Calculate Sun's position as a unit vector in Earth-centered coordinates
glm::dvec3 getSunDirectionDeepSeek(double julianDate) {
    // Days since J2000
    double d = julianDate - J2000;

    // Mean anomaly of the Sun (simplified circular orbit)
    double meanAnomaly = (357.529 + 0.98560028 * d) * M_PI / 180.0;
    meanAnomaly = fmod(meanAnomaly, 2 * M_PI);

    // Ecliptic longitude (circular orbit approximation)
    double eclipticLongitude = meanAnomaly; // In radians, with proper equinox

    // Convert ecliptic to equatorial coordinates
    double cosObl = cos(OBLIQUITY);
    double sinObl = sin(OBLIQUITY);

    double cosLon = cos(eclipticLongitude);
    double sinLon = sin(eclipticLongitude);

    // Sun position in equatorial coordinates (unit vector)
    glm::dvec3 sunDir;
    sunDir.x = cosLon;
    sunDir.y = sinLon * cosObl;
    sunDir.z = sinLon * sinObl;

    return glm::normalize(sunDir);
}


glm::dvec3 getSunDirectionChatGPT(std::chrono::sys_time<std::chrono::milliseconds> utc)
{
    double unixSeconds =
        std::chrono::duration<double>(
            utc.time_since_epoch()).count();

    double jd = unixSeconds / 86400.0 + 2440587.5;

    double n = jd - 2451545.0;

    double L =
        glm::radians(fmod(280.460 + 0.9856474 * n, 360.0));

    double g =
        glm::radians(fmod(357.528 + 0.9856003 * n, 360.0));

    double lambda =
        L
        + glm::radians(1.915) * sin(g)
        + glm::radians(0.020) * sin(2.0 * g);

    double epsilon = glm::radians(23.439);

    glm::dvec3 sunECI(
        cos(lambda),
        cos(epsilon) * sin(lambda),
        sin(epsilon) * sin(lambda));

    double gmst =
        fmod(280.46061837 + 360.98564736629 * n, 360.0);

    double theta = glm::radians(gmst);

    double c = cos(theta);
    double s = sin(theta);

    glm::dvec3 sunECEF(
         c * sunECI.x + s * sunECI.y,
        -s * sunECI.x + c * sunECI.y,
         sunECI.z);

    return sunECEF;
}

glm::dvec3 getSunDirectionDeepSeek(const std::chrono::sys_time<std::chrono::milliseconds>& utc) {
    return getSunDirectionDeepSeek(toJulianDateDeepSeek(utc));
}

glm::dvec3 getSunDirectionGithubCopilot(const std::chrono::sys_time<std::chrono::milliseconds>& utc) {
    // Get the Julian Date (JD) for calculations
    // JD 2000.0 = 2000-01-01 12:00:00 UTC (corresponds to Unix time 946728000000 ms)
    constexpr long long JD_2000_0_UNIX_MS = 946728000000LL;
    auto ms_since_epoch = utc.time_since_epoch().count();
    double days_since_j2000 = (ms_since_epoch - JD_2000_0_UNIX_MS) / (86400000.0);

    // Calculate the mean solar time (fraction of day since midnight UTC)
    long long ms_of_day = ms_since_epoch % 86400000LL;
    double frac_of_day = ms_of_day / 86400000.0;

    // Sun's ecliptic longitude (simplified, ignoring perturbations)
    // The sun completes ~365.25636 days per orbit, so about 0.9856°/day
    double days_since_perihelion = days_since_j2000 + 10.8; // Sun was near perihelion ~Jan 3, 2000
    double sun_ecliptic_longitude = glm::radians(280.46646 + 36000.76983 * (days_since_j2000 / 36525.0)
                                                  + 0.0003032 * std::pow(days_since_j2000 / 36525.0, 2));

    // Calculate Earth's axial tilt (obliquity of ecliptic)
    // Approximately 23.4393° with small variations
    double obliquity = glm::radians(23.4393 - 0.0130 * (days_since_j2000 / 36525.0));

    // Sun's position in ecliptic coordinates (assuming circular orbit at 1 AU)
    double sun_x_ecliptic = std::cos(sun_ecliptic_longitude);
    double sun_y_ecliptic = std::sin(sun_ecliptic_longitude);
    double sun_z_ecliptic = 0.0; // Sun stays on ecliptic plane

    // Convert sun position from ecliptic to equatorial coordinates
    double cos_obliquity = std::cos(obliquity);
    double sin_obliquity = std::sin(obliquity);

    double sun_x = sun_x_ecliptic;
    double sun_y = sun_y_ecliptic * cos_obliquity - sun_z_ecliptic * sin_obliquity;
    double sun_z = sun_y_ecliptic * sin_obliquity + sun_z_ecliptic * cos_obliquity;

    return glm::normalize(glm::dvec3(sun_x, sun_y, sun_z));
}

glm::dvec3 getSunDirectionMeta(const std::chrono::sys_time<std::chrono::milliseconds>& utc) {
    using namespace std::chrono;

    // 1. Convert time to Julian date
    // Unix epoch is 1970-01-01 00:00:00 UTC = JD 2440587.5
    double unix_seconds = duration<double>(utc.time_since_epoch()).count();
    double julian_date = unix_seconds / 86400.0 + 2440587.5;
    double d = julian_date - 2451545.0; // days since J2000.0

    // 2. Sun position in ECI frame, simplified circular orbit
    // Mean longitude of sun
    double L = glm::radians(280.460 + 0.9856474 * d);
    // Mean anomaly
    double g = glm::radians(357.528 + 0.9856003 * d);
    // Ecliptic longitude - ignore equation of center for circular orbit
    double ecliptic_lon = L; // For circular orbit: g term drops out

    // Obliquity of ecliptic ~23.44 deg
    double eps = glm::radians(23.439 - 0.0000004 * d);

    // Sun direction in ECI, +x=vernal equinox, +z=celestial north
    glm::dvec3 sun_eci;
    sun_eci.x = cos(ecliptic_lon);
    sun_eci.y = cos(eps) * sin(ecliptic_lon);
    sun_eci.z = sin(eps) * sin(ecliptic_lon);

    // 3. Rotate from ECI to ECEF: rotate by GMST around z axis
    // Greenwich Mean Sidereal Time, in radians
    double gmst = glm::radians(280.46061837 + 360.98564736629 * d);
    double cos_gmst = cos(gmst);
    double sin_gmst = sin(gmst);

    glm::dvec3 sun_ecef;
    sun_ecef.x =  cos_gmst * sun_eci.x + sin_gmst * sun_eci.y;
    sun_ecef.y = -sin_gmst * sun_eci.x + cos_gmst * sun_eci.y;
    sun_ecef.z =  sun_eci.z; // z axis same

    // Your coordinate system matches ECEF: +z=North, +x=lon0 lat0
    glm::dvec3 sun_dir = glm::normalize(sun_ecef);
    return  sun_dir;
}

// Returns Julian Date (days since J2000 epoch isn't needed, full JD is fine)
double toJulianDateGrok(const std::chrono::sys_time<std::chrono::milliseconds>& tp) {
    using namespace std::chrono;

    // sys_time epoch is 1970-01-01 00:00:00 UTC
    auto days_since_epoch = duration_cast<days>(tp.time_since_epoch());
    auto frac_days = tp - sys_days{days_since_epoch};  // remaining time of day

    // Julian Date at 1970-01-01 00:00 UTC is 2440587.5
    double jd = 2440587.5 + days_since_epoch.count();

    // Add fractional day (milliseconds precision)
    jd += duration<double, std::ratio<86400>>(frac_days).count();  // 86400 seconds/day

    return jd;
}

glm::dvec3 getSunDirectionGrok(const std::chrono::sys_time<std::chrono::milliseconds>& tp) {
    double jd = toJulianDateGrok(tp);
    double d = jd - 2451545.0;  // Days since J2000.0

    // Mean anomaly (degrees)
    double g = 357.529 + 0.98560028 * d;
    g = std::fmod(g, 360.0);
    if (g < 0) g += 360.0;

    // Mean longitude (degrees)
    double q = 280.459 + 0.98564736 * d;
    q = std::fmod(q, 360.0);
    if (q < 0) q += 360.0;

    // Ecliptic longitude (adjusted for aberration)
    double L = q + 1.915 * std::sin(glm::radians(g)) + 0.020 * std::sin(glm::radians(2 * g));
    L = std::fmod(L, 360.0);
    if (L < 0) L += 360.0;

    // Obliquity of the ecliptic (approx)
    double e = 23.439 - 0.00000036 * d;

    // Right Ascension (RA) and Declination (dec)
    double sinL = std::sin(glm::radians(L));
    double cosL = std::cos(glm::radians(L));
    double sine = std::sin(glm::radians(e));

    double tanRA = (std::cos(glm::radians(e)) * sinL) / cosL;
    double RA = glm::degrees(std::atan(tanRA));
    if (cosL < 0) RA += 180.0;  // Quadrant correction
    RA = std::fmod(RA, 360.0);
    if (RA < 0) RA += 360.0;

    double dec = glm::degrees(std::asin(sine * sinL));

    // Convert equatorial (RA, Dec) to Cartesian unit vector in Earth-centered frame
    // Your coordinate system: +X = lon=0/lat=0 (vernal equinox-ish direction at J2000), +Z = North Pole
    double ra_rad = glm::radians(RA);
    double dec_rad = glm::radians(dec);

    return glm::dvec3(
        std::cos(dec_rad) * std::cos(ra_rad),
        std::cos(dec_rad) * std::sin(ra_rad),
        std::sin(dec_rad)
    );
}

double to_julian_dateMistral(std::chrono::sys_time<std::chrono::milliseconds> tp) {
    auto ms = tp.time_since_epoch().count();
    double seconds = ms / 1000.0;
    double days = seconds / 86400.0;
    // JD for Unix epoch (1970-01-01 00:00:00 UTC) is 2440587.5
    return 2440587.5 + days;
}

// Returns the Sun's geometric mean longitude in radians
double sun_geometric_mean_longitudeMistral(double jd) {
    double T = (jd - 2451545.0) / 36525.0; // Julian centuries since J2000
    double L0 = 280.46646 + 36000.76983 * T + 0.0003032 * T * T;
    return std::fmod(L0, 360.0) * M_PI / 180.0;
}

void sun_positionMistral(double jd, double& declination, double& right_ascension) {
    double L0 = sun_geometric_mean_longitudeMistral(jd);
    declination = -23.439 * std::cos(L0 + 10.0 * M_PI / 180.0) * M_PI / 180.0;
    right_ascension = std::atan2(std::cos(23.439 * M_PI / 180.0) * std::sin(L0), std::cos(L0));
}

void to_lat_lonMistral(const glm::dvec3& point, double& lat, double& lon) {
    lat = std::asin(point.z);
    lon = std::atan2(point.y, point.x);
}

double local_hour_angleMistral(double jd, double lon, double right_ascension) {
    double GMST = 280.46061837 + 360.98564736629 * (jd - 2451545.0) + 0.000387933 * (jd - 2451545.0) * (jd - 2451545.0);
    GMST = std::fmod(GMST, 360.0) * M_PI / 180.0;
    double LST = GMST + lon;
    return LST - right_ascension;
}

bool is_daylightMistral(const glm::dvec3& point, std::chrono::sys_time<std::chrono::milliseconds> tp) {
    double jd = to_julian_dateMistral(tp);
    double declination, right_ascension;
    sun_positionMistral(jd, declination, right_ascension);

    double lat, lon;
    to_lat_lonMistral(point, lat, lon);

    double H = local_hour_angleMistral(jd, lon, right_ascension);
    double cos_theta = std::sin(lat) * std::sin(declination) + std::cos(lat) * std::cos(declination) * std::cos(H);
    double theta = std::acos(cos_theta);
    return theta < M_PI / 2.0; // True if daylight
}

//Some random solstice date in the past
constexpr std::chrono::sys_days solstice_day =
    std::chrono::year{2000} / std::chrono::June / std::chrono::day{21};

constexpr std::chrono::sys_time<std::chrono::milliseconds> solstice_epoch{
    std::chrono::time_point_cast<std::chrono::milliseconds>(
        static_cast<std::chrono::sys_seconds>(solstice_day))};

glm::dvec3 getSunDirectionHuman(const std::chrono::sys_time<std::chrono::milliseconds>& utc) {
    //Get time of day
    auto days = std::chrono::floor<std::chrono::days>(utc);
    auto timeSinceMidnight = utc - days;
    double dayFraction = timeSinceMidnight.count()/8.64e+7;

    //Get time since some arbitrary summer solstice
    auto timeSinceSolstice = (days-solstice_epoch).count();
    double yearFraction = timeSinceSolstice / (365.25*8.64e+7);

    //The sun is directly below London (longitude=0) at midnight
    glm::dvec3 sunDir(-1,0,0);

    //Rotation based on time of day
    double earthRotationAngle = -dayFraction * 2*M_PI;
    auto earthRotationMatrix = glm::rotate(earthRotationAngle, glm::dvec3(0,0,1));

    //Earth axial tilt, times sine of the annual rotation around to empirically simulate the effect of the Earth going around
    double annualRotationAngle = yearFraction * 2*M_PI;
    auto earthTiltMatrix = glm::rotate(glm::radians(23.439)*cos(annualRotationAngle), glm::dvec3(0,1,0));

    return glm::dvec3(earthRotationMatrix*earthTiltMatrix*glm::dvec4(sunDir,0));
}

glm::dvec3 getSunDirectionClaude(std::chrono::sys_time<std::chrono::milliseconds> utc)
{
    using namespace std::chrono;

    // Days since J2000.0 (2000-01-01 12:00:00 UTC)
    // J2000.0 = 946727935816 ms since Unix epoch (1970-01-01 00:00:00 UTC)
    constexpr long long j2000_ms = 946727935816LL;   // Unix ms of J2000.0
    const double d = (utc.time_since_epoch().count() - j2000_ms) / 86400000.0;

    // --- Low-precision solar coordinates (Astronomical Almanac, C24) ---
    // Mean longitude (degrees)
    const double L = std::fmod(280.460 + 0.9856474 * d, 360.0);
    // Mean anomaly (degrees → radians)
    const double g = (357.528 + 0.9856003 * d) * (M_PI / 180.0);
    // Ecliptic longitude (degrees → radians)
    const double lambda = (L + 1.915 * std::sin(g) + 0.020 * std::sin(2.0 * g))
                          * (M_PI / 180.0);

    // Obliquity of the ecliptic (degrees → radians), slowly drifts but ~constant here
    constexpr double epsilon = 23.439 * (M_PI / 180.0);

    // Ecliptic → equatorial (sun is in the ecliptic plane, so beta = 0)
    return glm::normalize(glm::dvec3(
        std::cos(lambda),
        std::cos(epsilon) * std::sin(lambda),
        std::sin(epsilon) * std::sin(lambda)
    ));
}

glm::dvec3 geoCoordinateToCartCoordinate(double longitude, double latitude) {
    double cosLat = cos(latitude);
    double sinLat = sin(latitude);
    double cosLong = cos(longitude);
    double sinLong = sin(longitude);
    return {
        cosLat*cosLong,
        cosLat*sinLong,
        sinLat};
}


int main() {
    std::chrono::sys_time<std::chrono::milliseconds> currentTime= std::chrono::sys_days{std::chrono::year{2012} / 1 / 1};

    std::chrono::milliseconds timeStep=std::chrono::minutes{1};

    //London
    double latitude=51.509865 *M_PI/180.0;
    double longitude=-0.118092 *M_PI/180.0;

    auto point = geoCoordinateToCartCoordinate(longitude, latitude);

    bool wasNight=false;

    std::vector<double> sunriseVector(366,0);
    std::vector<double> sunsetVector(366,0);
    //Keep looping until 2014 in one minute increments
    while (true) {
        //Get if it is night
        auto sunDirection = getSunDirectionHuman(currentTime);
        bool isNight = glm::dot(sunDirection, point) < 0.0;
        //bool isNight = !is_daylightMistral(point,currentTime);
        //Get if we just experienced a change
        bool sunset = (isNight && !wasNight);
        bool sunrise = (!isNight && wasNight);
        wasNight = isNight;

        //Get current time in a format we can print
        auto days = floor<std::chrono::days>(currentTime);
        std::chrono::year_month_day ymd{days};

        auto timeOfDay = currentTime- days;
        std::chrono::hh_mm_ss hms{timeOfDay};

        if (sunrise || sunset) {
            std::chrono::sys_days start_of_year = std::chrono::year{ymd.year()} / std::chrono::January / 1; // Start of the year


            int year =static_cast<int>(ymd.year());
            unsigned month =static_cast<unsigned>(ymd.month());
            unsigned day = static_cast<unsigned>(ymd.day());
            int hour=static_cast<int>(hms.hours().count());
            int minute=static_cast<int>(hms.minutes().count());
            std::chrono::days day_of_year = days-start_of_year;
            if (sunrise) {
                sunriseVector[day_of_year.count()]=(hour+minute/60.0);
            }
            else {
                sunsetVector[day_of_year.count()]=(hour+minute/60.0);
            }
            //std::cout << year<<"-"<<month<<"-"<<day<<" "<<hour<<":"<<minute<< (sunrise?" sunrise":" sunset") << std::endl;
        }

        if (static_cast<int>(ymd.year())>2012)
            break;
        currentTime+=timeStep;
    }

    for (int i = 0; i < 366;++i) {
        std::cout << i <<","<< sunriseVector[i] <<","<< sunsetVector[i] << std::endl;
    }
    return 0;
}