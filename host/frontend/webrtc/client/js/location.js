/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

'use strict';

function loadFile(onload_func) {
    let file, fr;
    let input = document.getElementById("locations_select_file");

    if (!input.files[0]) {
        alert("Please select a file ");
        return;
    }

    file = input.files[0];
    fr = new FileReader();
    fr.onload = () => onload_func(fr.result);
    fr.readAsText(file);
}

function parseXml(xmlstr) {
    let doc = new DOMParser().parseFromString(xmlstr, "text/xml");
    return getGpxData(doc.documentElement);
}

function getGpxData(node, result) {
    if (!result)
        result = { segments: [] };

    switch (node.nodeName) {
        case "name":
            result.name = node.textContent;
            break;

        case "trkseg":
            var segment = [];
            result.segments.push(segment)
            for (let i = 0; i < node.childNodes.length; i++) {
                var snode = node.childNodes[i];
                if (snode.nodeName == "trkpt") {
                    var trkpt = { loc: [parseFloat(snode.attributes["lat"].value), parseFloat(snode.attributes["lon"].value)] };
                    for (let j = 0; j < snode.childNodes.length; j++) {
                        var ssnode = snode.childNodes[j];
                        switch (ssnode.nodeName) {
                            case "time":
                                trkpt.time = new Date(ssnode.childNodes[0].data);
                                break;
                            case "ele":
                                trkpt.ele = parseFloat(ssnode.childNodes[0].data);
                                break;
                        }
                    }
                    segment.push(trkpt)
                }
            }
            break;
    }

    for (const child of node.childNodes) {
        getGpxData(child, result);
    }
    return result;
}

function getLatLng(segment) {
    let result = [];
    for (let i = 0; i < segment.length; i++) {
        result.push(new google.maps.LatLng(segment[i].loc[0], segment[i].loc[1]));
    }
    return result;
}

function getBounds(gpx_data) {
    let result = { s: 90.0, n: -90, e: -180.0, w: 180.0 };
    for (let i = 0; i < gpx_data.segments.length; i++) {
        for (let j = 0; j < gpx_data.segments[i].length; j++) {
            let point = gpx_data.segments[i][j];
            if (result.s > point.loc[0]) result.s = point.loc[0];
            if (result.n < point.loc[0]) result.n = point.loc[0];
            if (result.e < point.loc[1]) result.e = point.loc[1];
            if (result.w > point.loc[1]) result.w = point.loc[1];
        }
    }
    return result;
}

function visualizeLocationsData(xml) {

    let myLatlng = new google.maps.LatLng(-34.397, 150.644);
    let myOptions = {
        zoom: 8,
        center: myLatlng,
        mapTypeId: google.maps.MapTypeId.ROADMAP
    }

    let map = new google.maps.Map(document.getElementById("map_canvas"), myOptions);

    let filename= document.getElementById("locations_select_file").files[0];

    if (filename.type.match('\gpx')) {
        //Load GPX file
        let result = parseXml(xml);
        let bounds = getBounds(result);
        let points = getLatLng(result.segments[0]);

        let southWest = new google.maps.LatLng(bounds.s, bounds.w);
        let northEast = new google.maps.LatLng(bounds.n, bounds.e);
        bounds = new google.maps.LatLngBounds(southWest, northEast);
        map.fitBounds(bounds);

        let tripPath = new google.maps.Polyline({
        path: points,
        strokeColor: "#FF0000",
        strokeOpacity: 1.0,
        strokeWeight: 2
        });

        tripPath.setMap(map);
        return;

    }
    if(filename.type.match('\kml')){
        //Load KML file
        let geoXml = new geoXML3.parser({ map: map });
        geoXml.parseKmlString(xml);
        return;
    }

}

document.getElementById("locations_select_file").addEventListener("change", function () {
    loadFile(visualizeLocationsData);
});
