package com.example.iotparkingapp
//--------------------------------------------------//
//used for data transmissions between server and app
//data from server gets converted into this object
//--------------------------------------------------//
data class ParkingSpot(
    val spot_id: Int,
    val is_occupied: Int,
    val updated_at: String? //if we want to have timeslots
)