from supabase import create_client, Client
from dotenv import load_dotenv
import os
from datetime import datetime, timedelta
from zoneinfo import ZoneInfo
import pandas as pd
from statistics import mean

# Load environment variables
load_dotenv()

# Get Supabase URL and key
url = os.getenv("SUPABASE_URL")
key = os.getenv("SUPABASE_KEY")

# Create Supabase client
supabase: Client = create_client(url, key)

# Get sensor data
def get_sensor_data():
    response = supabase.table('sensor-data').select('*').execute()
    return response.data

# Get power output metric
def get_power_output_metric(sensor_data):
    if len(sensor_data) > 1:
        # Get current and previous power
        power_output = float(sensor_data[-1]['panel_power'])
        previous_power = float(sensor_data[-2]['panel_power'])
        # Calculate power delta
        power_delta = power_output - previous_power
        return power_output, power_delta
    else:
        return 0, None

# Get energy output metric
def get_energy_output_metric(sensor_data):


    # Get current date and time
    now = datetime.now(ZoneInfo("Europe/London"))

    # Reverse sensor data list (so most recent is first)
    sensor_data.reverse()

    # Power datapoints
    power_today = []
    power_yesterday = []

    # Get today's and yesterday's power readings
    for row in sensor_data:

        # Create datetime object
        date = datetime.fromisoformat(row['timestamp'])

        # If the datapoint is from today...
        if date >= (now - timedelta(hours=24)): 
            power_today.append(row)
        elif date >= (now - timedelta(hours=48)):
            power_yesterday.append(row)

    if len(power_today) > 0:

        # Compute time elapsed today (s)
        elapsed_seconds_today = (pd.to_datetime(power_today[0]['timestamp']) - pd.to_datetime(power_today[-1]['timestamp'])).total_seconds()

        # Compute mean power today (mW)
        mean_power_today = mean(datapoint['panel_power'] for datapoint in power_today)

        # Compute energy today (mWh)
        energy_today = mean_power_today * (elapsed_seconds_today/3600)

    else:

        return 0, None

    if len(power_yesterday) > 0:

        # Compute time elapsed yesterday (s)

        elapsed_seconds_yesterday = (pd.to_datetime(power_yesterday[0]['timestamp']) - pd.to_datetime(power_yesterday[-1]['timestamp'])).total_seconds()

        # Compute mean power yesterday (mW)
        mean_power_yesterday = mean(datapoint['panel_power'] for datapoint in power_yesterday)

        # Compute energy yesterday (mWh)
        energy_yesterday = mean_power_yesterday * (elapsed_seconds_yesterday/3600)

        return energy_today, f"{round(energy_today-energy_yesterday)} mWh"

    else:

        return energy_today, None


def get_co2_offset(energy_output, energy_delta):

    CO2_EQ = 144 # kg CO2 per MWh of electricity

    if energy_output and energy_delta:
        return (energy_output / 1000000) * 144, f"{round((energy_delta / 1000000) * 144, 1)} kg"
    elif energy_output:
        return (energy_output / 1000000) * 144, None
    else:
        return 0, None


def get_last_comm(sensor_data):

    # Calculate time of last communication (in seconds)
    elapsed_seconds = (datetime.now(ZoneInfo("Europe/London")) - pd.to_datetime(sensor_data[-0]['timestamp'])).total_seconds()

    print(elapsed_seconds)

    if elapsed_seconds < 60:
        delta = round(elapsed_seconds)
        last_comm = f"{round(delta)}s ago"
    elif elapsed_seconds < 3600:
        delta = round(elapsed_seconds/60)
        last_comm = f"{delta} min ago"
    elif elapsed_seconds < 86400:
        delta = round(elapsed_seconds/3600)
        if delta <= 1:
            last_comm = f"{delta} hour ago"
        else:
            last_comm = f"{delta} hours ago"
    elif elapsed_seconds < 604800:
        delta = round(elapsed_seconds/86400)
        if delta <= 1:
            last_comm = f"{delta} day ago"
        else:
            last_comm = f"{delta} days ago"
    else:
        last_comm = "Long ago"

    return last_comm





    
