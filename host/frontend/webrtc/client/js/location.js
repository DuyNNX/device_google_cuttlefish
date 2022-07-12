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

// Start DOM Parser
/*
if (typeof (DOMParser) == 'undefined') {
    DOMParser = function () { }
    DOMParser.prototype.parseFromString = function (str, contentType) {
    if (typeof (ActiveXObject) != 'undefined') {
        var xmldata = new ActiveXObject('MSXML.DomDocument');
        xmldata.async = false;
        xmldata.loadXML(str);
        return xmldata;
    } else if (typeof (XMLHttpRequest) != 'undefined') {
        var xmldata = new XMLHttpRequest;
        if (!contentType) {
        contentType = 'application/xml';
        }
        xmldata.open('GET', 'data:' + contentType + ';charset=utf-8,' + encodeURIComponent(str), false);
        if (xmldata.overrideMimeType) {
        xmldata.overrideMimeType(contentType);
        }
        xmldata.send(null);
        return xmldata.responseXML;
    }
    }
}
*/

function loadFile(input, onload_func) {
    var input, file, fr;
    console.log(input.files[0]);

    if (typeof window.FileReader !== 'function') {
    alert("The file API isn't supported on this browser yet.");
    return;
    }

    if (!input) {
    alert("Um, couldn't find the fileinput element.");
    }
    else if (!input.files) {
    alert("This browser doesn't seem to support the `files` property of file inputs.");
    }
    else if (!input.files[0]) {
    alert("Please select a file before clicking 'Load'");
    }
    else {
    file = input.files[0];
    fr = new FileReader();
    fr.onload = receivedText;
    fr.readAsText(file);
    }

    function receivedText() {
    onload_func(fr.result);
    }
}

function parseXml(xmlstr) {
    var doc = new DOMParser().parseFromString(xmlstr, "text/xml");
    return get_gpx_data(doc.documentElement);
}

function get_gpx_data(node, result) {
    if (!result)
    result = { segments: [] };

    switch (node.nodeName) {
    case "name":
        var p = $("<p />");
        p.text(node.nodeName + " = " + node.textContent);
        result.name = node.textContent;
        $("#log").append(p);
        break;

    case "trkseg":
        var segment = [];
        result.segments.push(segment)
        for (var i = 0; i < node.childNodes.length; i++) {
        var snode = node.childNodes[i];
        if (snode.nodeName == "trkpt") {
            var trkpt = { loc: [parseFloat(snode.attributes["lat"].value), parseFloat(snode.attributes["lon"].value)] };
            for (var j = 0; j < snode.childNodes.length; j++) {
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

    for (var i = 0; i < node.childNodes.length; i++) {
    get_gpx_data(node.childNodes[i], result);
    }
    return result;
}

function convert_to_latlng(segment) {
    var result = [];
    for (var i = 0; i < segment.length; i++) {
    result.push(new google.maps.LatLng(segment[i].loc[0], segment[i].loc[1]));
    }
    return result;
}

function get_bounds(gpx_data) {
    var result = { s: 90.0, n: -90, e: -180.0, w: 180.0 };
    for (var i = 0; i < gpx_data.segments.length; i++) {
    for (var j = 0; j < gpx_data.segments[i].length; j++) {
        var point = gpx_data.segments[i][j];
        if (result.s > point.loc[0]) result.s = point.loc[0];
        if (result.n < point.loc[0]) result.n = point.loc[0];
        if (result.e < point.loc[1]) result.e = point.loc[1];
        if (result.w > point.loc[1]) result.w = point.loc[1];
    }
    }
    return result;
}


$("#btnLoad").click(function () {
    console.log("Enter button load")
    loadFile($("#fileinput")[0], function (xml) {

    var myLatlng = new google.maps.LatLng(-34.397, 150.644);
    var myOptions = {
        zoom: 8,
        center: myLatlng,
        mapTypeId: google.maps.MapTypeId.ROADMAP
    }

    var map = new google.maps.Map(document.getElementById("map_canvas"), myOptions);

    var filename= $("#fileinput")[0].files[0];

    if (filename.type.match('\gpx')) {
        //Load GPX file
        result = parseXml(xml);
        var bounds = get_bounds(result);
        var points = convert_to_latlng(result.segments[0]);

        var southWest = new google.maps.LatLng(bounds.s, bounds.w);
        var northEast = new google.maps.LatLng(bounds.n, bounds.e);
        var bounds = new google.maps.LatLngBounds(southWest, northEast);
        map.fitBounds(bounds);


        var tripPath = new google.maps.Polyline({
        path: points,
        strokeColor: "#FF0000",
        strokeOpacity: 1.0,
        strokeWeight: 2
        });

        tripPath.setMap(map);

        var table = new Tabulator("#location-table", {
        data: result.segments[0],           //load row data from array
        layout: "fitColumns",      //fit columns to width of table
        responsiveLayout: "hide",  //hide columns that don't fit on the table
        tooltips: true,            //show tool tips on cells
        addRowPos: "top",          //when adding a new row, add it to the top of the table
        history: true,             //allow undo and redo actions on the table
        pagination: "local",       //paginate the data
        paginationSize: 10,         //allow 7 rows per page of data
        movableColumns: true,      //allow column order to be changed
        resizableRows: true,       //allow row order to be changed
        initialSort: [             //set the initial sort order of the data
            { column: "name", dir: "asc" },
        ],
        columns: [
            { title: "Location", field: "loc", editor: "input" },               //define the table columns
            { title: "Elevation", field: "ele", width: 95, editor: "select" },
            { title: "Time Stamp", field: "time", width: 130, sorter: "date" },
        ],
        });

    } else if(filename.type.match('\kml')){
        //Load KML file
        var geoXml = new geoXML3.parser({ map: map });
        geoXml.parseKmlString(xml);
        //console.log(geoXml.docs[0].placemarks);


        var result = [];
        var len = geoXml.docs[0].placemarks.length;
        for (var i = 0; i < len-1; i++) {
        if( geoXml.docs[0].placemarks[i].Point){
            result.push({
            latitude:  geoXml.docs[0].placemarks[i].Point.coordinates[0].lat,
            longitude: geoXml.docs[0].placemarks[i].Point.coordinates[0].lng,
            altitude:  geoXml.docs[0].placemarks[i].Point.coordinates[0].alt,
            name:  geoXml.docs[0].placemarks[i].name,
            description:  geoXml.docs[0].placemarks[i].description,
            });
        }

        }
        //console.log(result);
        var table = new Tabulator("#location-table", {
        data:result,           //load row data from array
        layout: "fitColumns",      //fit columns to width of table
        responsiveLayout: "hide",  //hide columns that don't fit on the table
        tooltips: true,            //show tool tips on cells
        addRowPos: "top",          //when adding a new row, add it to the top of the table
        history: true,             //allow undo and redo actions on the table
        pagination: "local",       //paginate the data
        paginationSize: 10,         //allow 7 rows per page of data
        movableColumns: true,      //allow column order to be changed
        resizableRows: true,       //allow row order to be changed
        initialSort: [             //set the initial sort order of the data
            { column: "name", dir: "asc" },
        ],
        columns: [
            { title: "name", field: "name", editor: "input" },
            { title: "latitude", field: "latitude", editor: "input" },
            { title: "longitude", field: "longitude", editor: "input" },
            { title: "altitude", field: "altitude", editor: "input" },
            { title: "description", field: "description", editor: "input" },
        ],
        });
    }


    //trigger download of data.csv file
    document.getElementById("download-csv").addEventListener("click", function () {
        table.download("csv", "data.csv");
    });

    //trigger download of data.json file
    document.getElementById("download-json").addEventListener("click", function () {
        table.download("json", "data.json");
    });

    });
});
