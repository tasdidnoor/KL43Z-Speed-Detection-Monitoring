#!/bin/bash

# needs to be ran from the folder the script lives in (same folder as SpeedLog.log)
cd "$(dirname "$0")"                           # gets current path, only takes dir and cd to there

LOG="SpeedLog.log"                             # { defining variables (filename)
DB="Database.txt"                              # }

# first run: create an empty database
[ -f "$DB" ] || : > "$DB"                      # if DB doesn't exist, make DB and input :(nop command)

calc_fine() {                                  # define function called calc_fine
    local dv=$(( $1 - $2 ))                    # takes in two input's (speed and limit) subtraction and input into dv
    if [ "$dv" -lt 10 ]; then                  # dv = how much overspeed ; if lt 10, no fine
        echo 0
    elif [ "$dv" -lt 20 ]; then                # if lt 20, fine = 50
        echo 50
    elif [ "$dv" -lt 30 ]; then                # if lt 30, fine = 100
        echo 100
    else
        echo $(( 100 + 10 * (dv - 30) ))       # any other number, add 100 (n-30 times)
    fi
}

while true; do
    if [ -f "$LOG" ]; then                     # only continue if log-file exists

        # Step 1: last ID in the database and in the log
        db_last=$(tail -n 1 "$DB" | cut -d: -f1)                 # takes last line in db | pipes it to cut, which seperates by : and only keep field 1
        db_last="${db_last//[^0-9]/}"                            # deletes every character that's not a digit in db_last and plugs back in
        db_last=${db_last:-0}                                    # if variable empty, use 0 (database_lastid = 0)

        # only lines that look like ID:Speed:Limit (skips the PuTTY header)
        log_last=$(grep -E '^[0-9]+:[0-9]+:[0-9]+' "$LOG" | tail -n 1 | cut -d: -f1) # same, as before but only takes logs in format n:n:n
        log_last="${log_last//[^0-9]/}"                          # deletes every character that's not a digit in log_last
        log_last=${log_last:-0}                                  # if varriable empty, use 0 (log_lastId = 0)

        # Step 2: anything new?
        if [ "$log_last" -gt "$db_last" ]; then                  # if last log is gt last db = something new

            grep -E '^[0-9]+:[0-9]+:[0-9]+' "$LOG" | while IFS=: read -r id speed limit; do  # grep all lines in format n:n:n ; set field seperator to : and read three values and assign them into the 3 variables
                id="${id//[^0-9]/}"                              # { get rid of any character excep 0-9
                speed="${speed//[^0-9]/}"
                limit="${limit//[^0-9]/}"                        # }

                if [ "$id" -gt "$db_last" ] && [ "$id" -le "$log_last" ]; then  # if current id gt db_last and le log_last, then
                    # Step 3: fine, then append to the database
                    fine=$(calc_fine "$speed" "$limit")                         # calculate fine with speed and limit as input
                    echo "$id:$speed:$limit:$fine" >> "$DB"                     # append to the DB (Database.txt)
                fi
            done
        fi
    fi

    sleep 10                                                    # checks every 10 seconds
done

