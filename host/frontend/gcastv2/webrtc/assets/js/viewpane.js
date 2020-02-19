// Check if deviceScreen object has already been declared.
// If not already declared, we will retrieve this element based on the ID
if (typeof deviceScreen == 'undefined') {
    const deviceScreen = document.getElementById('deviceScreen');
}

const resizeButton = document.getElementById('resizeButton');
resizeButton.addEventListener('click', resizeDeviceScreen);

// Get window dimensions. These will be used to set the min size for the
// video element.
var frameHeight = self.innerHeight;
var frameWidth = self.innerWidth;
// This will be used to set the max size for the video element.
// Ex. 0.9 means that the video element will be at most 90% of the windowSize
var maxVideoRatio = 0.9;

function resizeDeviceScreen() {
    // Capture/derive all the relevant dimensions
    var viewportHeight = window.innerHeight;
    var viewportWidth = window.innerWidth;
    const maxHeight = viewportHeight * maxVideoRatio;
    const maxWidth = viewportWidth * maxVideoRatio;
    const videoWidth = deviceScreen.videoWidth;
    const videoHeight = deviceScreen.videoHeight;

    // Create a ratio for the height and width with repsect to the
    // maximum allowed if you want to keep the video within the viewpane
    const heightRatio = videoHeight / maxHeight;
    const widthRatio = videoWidth / maxWidth;

    if (heightRatio <= 1 && widthRatio <= 1) {
        deviceScreen.setAttribute('height', videoHeight);
        deviceScreen.setAttribute('width', videoWidth);
    }
    else {
        deviceScreen.setAttribute('height', maxHeight);
        deviceScreen.setAttribute('width', maxWidth);
    }
}

// Listen for the 'play' event on the primary video element
deviceScreen.addEventListener('play', resizeDeviceScreen);
//window.addEventListener('resize', resizeDeviceScreen);


// Resizing the HTML object using an EventListener is too resource intensive
// Let's put in place a timer so that we wait a while before resizing the
// video element.
var resizeTimer;
