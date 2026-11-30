package com.example.iotparkingapp

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import com.example.iotparkingapp.ui.theme.IoTParkingAppTheme
import kotlinx.coroutines.delay

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            IoTParkingAppTheme {
                Scaffold(modifier = Modifier.fillMaxSize()) { innerPadding ->
                    ParkingScreen(modifier = Modifier.padding(innerPadding))
                }
            }
        }
    }
}

@Composable
fun ParkingScreen(modifier: Modifier = Modifier) {
    //Get data
    //Parse data
    //Display data
    //Repeat every 10 seconds

    //THIS WILL BE USED LATER
    //var spots by remember { mutableStateOf<List<ParkingSpot>>(emptyList()) }

    //temp
    var spots by remember {
        mutableStateOf(
            listOf(
                ParkingSpot(1, 0, null),
                ParkingSpot(2, 1, null),
                ParkingSpot(3, 0, null),
                ParkingSpot(4, 1, null),
                ParkingSpot(5, 0, null)
            )
        )
    }

    //LaunchedEffect does something when you launch it, wow!
    //We want this to repeat, for now, add a refresh button later, or subscription/provider model
    LaunchedEffect(Unit) {
        while (true) {
            //spots = ParkingApi.instance.getSpots()  <- USE WHEN SERVER UP!!!
            delay(10_000)
        }
    }
    //Very basic and rudimentary display
    Column {
        spots.forEach { spot ->
            Text("Spot ${spot.spot_id}: ${if (spot.is_occupied == 1) "Occupied" else "Available"}")
        }
    }
}


