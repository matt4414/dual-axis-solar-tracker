import streamlit as st

# Set session state
if "logged_in" not in st.session_state:
    st.session_state.logged_in = False

# User authentication functions
def login():
    if st.button("Log in"):
        st.session_state.logged_in = True
        st.rerun()
def logout():
    if st.button("Log out"):
        st.session_state.logged_in = False
        st.rerun()

# Auto-reload every 10s
@st.fragment(run_every="5s")
def dashboard():

    login_page = st.Page(login, title="Log in", icon=":material/login:")
    logout_page = st.Page(logout, title="Log out", icon=":material/logout:")

    summary = st.Page(
        "system/summary.py", title="Summary", icon=":material/dashboard:"
    )

    battery = st.Page(
        "system/battery.py", title="Battery management", icon=":material/battery_4_bar:"
    )

    notifications = st.Page(
        "system/notifications.py", title="Notifications", icon=":material/notifications:"
    )

    panel1 = st.Page(
        "panels/panel1.py", title="Solar panel 1", icon=":material/sunny:"
    )


    if st.session_state.logged_in:
        pg = st.navigation(
            {
                "Account": [logout_page],
                "System": [summary, battery, notifications],
                "Solar panels": [panel1]
            }
        )
    else:
        pg = st.navigation([login_page])


    pg.run()

dashboard()
