# Optional: refresh the bundled source imagery. No network access at runtime.
$ErrorActionPreference = 'Stop'
function Download($name,$url) {
    $dest = Join-Path $PSScriptRoot "$name.jpg"
    curl.exe -fsSL --retry 2 "$url" -o "$dest"
    if ($LASTEXITCODE) { throw "Failed to download $name" }
}
foreach ($name in 'mercury','venus_atmosphere','earth_daymap','earth_clouds','earth_nightmap','moon','mars','jupiter','saturn','uranus','neptune') {
    Download $name "https://www.solarsystemscope.com/textures/download/2k_$name.jpg"
}
foreach ($name in 'jup1vss2','jup2vss2','jup3vss2','jup4vss2','sat2vss2','sat5vss2','ura5vuu2','nep1vuu2','mar1kuu2','mar2kuu2') {
    Download $name "https://space.jpl.nasa.gov/tmaps/pix/$name.jpg"
}
Download ceres 'https://astrogeology.usgs.gov/ckan/dataset/6ad84c9a-1fad-4869-b4f6-b52c5c2ace36/resource/9f757a65-8d8a-4349-a72d-8062387574b3/download/ceres_dawn_fc_dlr_global_feb2016_1024.jpg'
Download pluto 'https://assets.science.nasa.gov/content/dam/science/psd/photojournal/pia/pia19/pia19956/PIA19956.jpg'
