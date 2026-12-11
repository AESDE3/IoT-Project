package com.example.iotparkingapp
import retrofit2.Retrofit
import retrofit2.converter.gson.GsonConverterFactory
import retrofit2.http.GET

// Defines the HTTP calls the app makes to the FastAPI backend.
interface ParkingApi {

    // Fetches current parking-space states; suspend lets Retrofit run in a coroutine.
    @GET("api/spots")
    suspend fun getSpots(): List<ParkingSpot>

    companion object {
        // Use the PC hotspot address on a physical phone; the emulator uses 10.0.2.2.
        private const val BASE_URL = "http://192.168.137.1:8000/"

        // Builds one reusable Retrofit client and converts JSON responses to Kotlin objects.
        val instance = Retrofit.Builder()
            .baseUrl(BASE_URL)
            .addConverterFactory(GsonConverterFactory.create())
            .build()
            .create(ParkingApi::class.java)
    }
}